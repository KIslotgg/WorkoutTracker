#pragma once
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include "workout_storage.hpp"
#include "exercise_api_client.hpp"

class WorkoutServer : public QObject {
    Q_OBJECT
public:
    explicit WorkoutServer(const QString &dbPath, QObject *parent = nullptr);

    bool start(quint16 port);
    quint16 port() const;
    void setExternalApiUrl(const QUrl &url);

private slots:
    void onNewConnection();

private:
    void processLine(QTcpSocket *socket, const QByteArray &line);
    void sendJson(QTcpSocket *socket, const QJsonObject &obj);

    QTcpServer m_tcpServer;
    WorkoutStorage m_storage;
    ExerciseApiClient m_apiClient;
};
