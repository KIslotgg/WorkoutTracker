#include "exercise_api_client.hpp"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>

ExerciseApiClient::ExerciseApiClient(QObject *parent)
    : QObject(parent),
      m_apiUrl("https://wger.de/api/v2/exerciseinfo/?language=2&limit=10") {}

void ExerciseApiClient::setApiUrl(const QUrl &url) {
    m_apiUrl = url;
}

QUrl ExerciseApiClient::apiUrl() const {
    return m_apiUrl;
}

void ExerciseApiClient::fetchExercises() {
    QNetworkRequest request(m_apiUrl);
    request.setTransferTimeout(3000);
    QNetworkReply *reply = m_manager.get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonArray baseList = fallbackExercises();
        if (reply->error() == QNetworkReply::NoError) {
            QJsonArray parsed = parseApiResponse(reply->readAll());
            if (!parsed.isEmpty()) {
                for (const QJsonValue &v : parsed) {
                    baseList.append(v);
                }
                emit exercisesReady(baseList, "external_api");
                return;
            }
        }
        emit exercisesReady(baseList, "local_cache");
    });
}

QJsonArray ExerciseApiClient::parseApiResponse(const QByteArray &rawJson) {
    QJsonArray result;
    QJsonDocument doc = QJsonDocument::fromJson(rawJson);
    if (!doc.isObject()) {
        return result;
    }
    QJsonArray results = doc.object().value("results").toArray();
    for (const QJsonValue &val : results) {
        QJsonObject obj = val.toObject();
        QString name = obj.value("name").toString();
        if (name.isEmpty()) {
            QJsonArray translations = obj.value("translations").toArray();
            if (!translations.isEmpty()) {
                name = translations.first().toObject().value("name").toString();
            }
        }
        QString category = obj.value("category").toObject().value("name").toString("Общая группа");
        if (!name.isEmpty()) {
            QJsonObject item;
            item["name"] = name;
            item["category"] = category;
            result.append(item);
        }
    }
    return result;
}

QJsonArray ExerciseApiClient::fallbackExercises() {
    QJsonArray arr;
    const QList<QPair<QString, QString>> defaults = {
        {"Жим штанги лежа", "Грудь"},
        {"Приседания со штангой", "Ноги"},
        {"Становая тяга", "Спина"},
        {"Армейский жим стоя", "Плечи"},
        {"Сгибания на бицепс со штангой", "Руки"},
        {"Подтягивания на перекладине", "Спина"},
        {"Отжимания на брусьях", "Грудь / Трицепс"},
        {"Тяга штанги в наклоне", "Спина"}
    };
    for (const auto &pair : defaults) {
        QJsonObject obj;
        obj["name"] = pair.first;
        obj["category"] = pair.second;
        arr.append(obj);
    }
    return arr;
}
