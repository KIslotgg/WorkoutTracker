#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonArray>
#include <QUrl>

class ExerciseApiClient : public QObject {
    Q_OBJECT
public:
    explicit ExerciseApiClient(QObject *parent = nullptr);

    void setApiUrl(const QUrl &url);
    QUrl apiUrl() const;
    void fetchExercises();

    static QJsonArray parseApiResponse(const QByteArray &rawJson);
    static QJsonArray fallbackExercises();

signals:
    void exercisesReady(const QJsonArray &exercises, const QString &source);

private:
    QNetworkAccessManager m_manager;
    QUrl m_apiUrl;
};
