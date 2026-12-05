#include "workout_server.hpp"
#include "stats_calculator.hpp"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

WorkoutServer::WorkoutServer(const QString &dbPath, QObject *parent)
    : QObject(parent), m_storage(dbPath), m_apiClient(this) {
    connect(&m_tcpServer, &QTcpServer::newConnection, this, &WorkoutServer::onNewConnection);
}

bool WorkoutServer::start(quint16 port) {
    if (!m_storage.open()) {
        return false;
    }
    return m_tcpServer.listen(QHostAddress::Any, port);
}

quint16 WorkoutServer::port() const {
    return m_tcpServer.serverPort();
}

void WorkoutServer::setExternalApiUrl(const QUrl &url) {
    m_apiClient.setApiUrl(url);
}

void WorkoutServer::onNewConnection() {
    while (m_tcpServer.hasPendingConnections()) {
        QTcpSocket *socket = m_tcpServer.nextPendingConnection();
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
            while (socket->canReadLine()) {
                QByteArray line = socket->readLine().trimmed();
                if (!line.isEmpty()) {
                    processLine(socket, line);
                }
            }
        });
        connect(socket, &QTcpSocket::disconnected, socket, &QTcpSocket::deleteLater);
    }
}

void WorkoutServer::processLine(QTcpSocket *socket, const QByteArray &line) {
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        QJsonObject resp;
        resp["error"] = "Некорректный формат JSON";
        sendJson(socket, resp);
        return;
    }

    QJsonObject req = doc.object();
    QString command = req.value("command").toString();

    if (command == "add_workout") {
        QString exercise = req.value("exercise").toString();
        double weight = req.value("weight").toDouble();
        int reps = req.value("reps").toInt();

        double prevBest = m_storage.getBestOneRepMax(exercise);
        double oneRm = StatsCalculator::calculateOneRepMax(weight, reps);
        double volume = StatsCalculator::calculateVolume(weight, reps);

        if (!m_storage.addWorkout(exercise, weight, reps, oneRm, volume)) {
            QJsonObject resp;
            resp["error"] = "Неверные параметры тренировки";
            sendJson(socket, resp);
            return;
        }

        bool isRecord = StatsCalculator::isNewRecord(oneRm, prevBest);
        QJsonObject resp;
        resp["type"] = "workout_added";
        resp["exercise"] = exercise;
        resp["one_rm"] = oneRm;
        resp["volume"] = volume;
        resp["is_record"] = isRecord;
        sendJson(socket, resp);
    } else if (command == "history") {
        QJsonArray records = m_storage.fetchHistory(60);
        QJsonObject summary = StatsCalculator::summarizeHistory(records);
        QJsonObject resp;
        resp["type"] = "history";
        resp["records"] = records;
        resp["summary"] = summary;
        sendJson(socket, resp);
    } else if (command == "exercises") {
        QMetaObject::Connection *conn = new QMetaObject::Connection();
        *conn = connect(&m_apiClient, &ExerciseApiClient::exercisesReady, this,
                        [this, socket, conn](const QJsonArray &exercises, const QString &source) {
            QObject::disconnect(*conn);
            delete conn;
            if (socket->state() == QAbstractSocket::ConnectedState) {
                QJsonObject resp;
                resp["type"] = "exercises";
                resp["source"] = source;
                resp["items"] = exercises;
                sendJson(socket, resp);
            }
        });
        m_apiClient.fetchExercises();
    } else {
        QJsonObject resp;
        resp["error"] = "Неизвестная команда: " + command;
        sendJson(socket, resp);
    }
}

void WorkoutServer::sendJson(QTcpSocket *socket, const QJsonObject &obj) {
    QByteArray payload = QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
    socket->write(payload);
    socket->flush();
}
