#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QTcpSocket>
#include <QTcpServer>
#include <QSignalSpy>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "stats_calculator.hpp"
#include "workout_storage.hpp"
#include "exercise_api_client.hpp"
#include "workout_server.hpp"

class WorkoutTests : public QObject {
    Q_OBJECT
private slots:
    void testStatsCalculator();
    void testWorkoutStorage();
    void testExerciseApiClient();
    void testWorkoutServerProtocol();
};

void WorkoutTests::testStatsCalculator() {
    QCOMPARE(StatsCalculator::calculateVolume(100.0, 5), 500.0);
    QCOMPARE(StatsCalculator::calculateVolume(-10.0, 5), 0.0);
    QCOMPARE(StatsCalculator::calculateVolume(100.0, 0), 0.0);

    QCOMPARE(StatsCalculator::calculateOneRepMax(100.0, 1), 100.0);
    QCOMPARE(StatsCalculator::calculateOneRepMax(100.0, 6), 120.0);
    QCOMPARE(StatsCalculator::calculateOneRepMax(0.0, 5), 0.0);

    QVERIFY(StatsCalculator::isNewRecord(125.0, 120.0));
    QVERIFY(!StatsCalculator::isNewRecord(115.0, 120.0));

    QJsonArray arr;
    arr.append(QJsonObject{{"exercise", "Жим лежа"}, {"weight", 100.0}, {"reps", 6}});
    arr.append(QJsonObject{{"exercise", "Жим лежа"}, {"weight", 110.0}, {"reps", 3}});
    QJsonObject summary = StatsCalculator::summarizeHistory(arr);
    QCOMPARE(summary.value("total_sets").toInt(), 2);
    QCOMPARE(summary.value("total_volume").toDouble(), 930.0);
    QCOMPARE(summary.value("records").toArray().size(), 1);
}

void WorkoutTests::testWorkoutStorage() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    WorkoutStorage storage(dir.filePath("test_workouts.db"));
    QVERIFY(storage.open());

    QVERIFY(!storage.addWorkout("", 50.0, 5, 58.3, 250.0));
    QVERIFY(storage.addWorkout("Приседания", 100.0, 6, 120.0, 600.0));
    QVERIFY(storage.addWorkout("Приседания", 110.0, 6, 132.0, 660.0));

    QCOMPARE(storage.getBestOneRepMax("Приседания"), 132.0);
    QJsonArray history = storage.fetchHistory(10);
    QCOMPARE(history.size(), 2);
    QCOMPARE(history.last().toObject().value("weight").toDouble(), 110.0);
}

void WorkoutTests::testExerciseApiClient() {
    QByteArray sampleJson = R"({
        "results": [
            {"name": "Bench Press", "category": {"name": "Chest"}},
            {"translations": [{"name": "Squat"}], "category": {"name": "Legs"}}
        ]
    })";
    QJsonArray parsed = ExerciseApiClient::parseApiResponse(sampleJson);
    QCOMPARE(parsed.size(), 2);
    QCOMPARE(parsed.at(0).toObject().value("name").toString(), QString("Bench Press"));
    QCOMPARE(parsed.at(1).toObject().value("name").toString(), QString("Squat"));

    QTcpServer mockApi;
    QVERIFY(mockApi.listen(QHostAddress::LocalHost, 0));
    connect(&mockApi, &QTcpServer::newConnection, this, [&mockApi, sampleJson]() {
        QTcpSocket *client = mockApi.nextPendingConnection();
        connect(client, &QTcpSocket::readyRead, client, [client, sampleJson]() {
            client->readAll();
            QByteArray httpResp =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: application/json\r\n"
                "Content-Length: " + QByteArray::number(sampleJson.size()) + "\r\n\r\n" + sampleJson;
            client->write(httpResp);
            client->disconnectFromHost();
        });
    });

    ExerciseApiClient apiClient;
    apiClient.setApiUrl(QUrl(QString("http://127.0.0.1:%1/api").arg(mockApi.serverPort())));
    QSignalSpy spy(&apiClient, &ExerciseApiClient::exercisesReady);
    apiClient.fetchExercises();
    QVERIFY(spy.wait(3000));
    QCOMPARE(spy.first().at(1).toString(), QString("external_api"));
}

void WorkoutTests::testWorkoutServerProtocol() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    WorkoutServer server(dir.filePath("server_test.db"));
    QVERIFY(server.start(0));
    QVERIFY(server.port() > 0);

    QTcpSocket socket;
    QSignalSpy connSpy(&socket, &QTcpSocket::connected);
    socket.connectToHost(QHostAddress::LocalHost, server.port());
    QVERIFY(connSpy.wait(3000));

    socket.write("bad json\n");
    socket.flush();
    QTRY_VERIFY(socket.canReadLine());
    QJsonDocument badResp = QJsonDocument::fromJson(socket.readLine());
    QVERIFY(badResp.object().contains("error"));

    socket.write("{\"command\":\"add_workout\",\"exercise\":\"Становая тяга\",\"weight\":140,\"reps\":5}\n");
    socket.flush();
    QTRY_VERIFY(socket.canReadLine());
    QJsonDocument addResp = QJsonDocument::fromJson(socket.readLine());
    QCOMPARE(addResp.object().value("type").toString(), QString("workout_added"));
    QCOMPARE(addResp.object().value("is_record").toBool(), true);

    socket.write("{\"command\":\"history\"}\n");
    socket.flush();
    QTRY_VERIFY(socket.canReadLine());
    QJsonDocument histResp = QJsonDocument::fromJson(socket.readLine());
    QCOMPARE(histResp.object().value("type").toString(), QString("history"));
    QCOMPARE(histResp.object().value("records").toArray().size(), 1);

    socket.write("{\"command\":\"unknown_cmd\"}\n");
    socket.flush();
    QTRY_VERIFY(socket.canReadLine());
    QJsonDocument unkResp = QJsonDocument::fromJson(socket.readLine());
    QVERIFY(unkResp.object().contains("error"));
}

QTEST_MAIN(WorkoutTests)
#include "test_workout.moc"
