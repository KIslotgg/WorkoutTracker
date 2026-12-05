#pragma once
#include <QJsonArray>
#include <QSqlDatabase>
#include <QString>

class WorkoutStorage {
public:
    explicit WorkoutStorage(const QString &dbPath);
    ~WorkoutStorage();

    bool open();
    bool addWorkout(const QString &exercise, double weight, int reps, double oneRm, double volume);
    QJsonArray fetchHistory(int limit = 60) const;
    double getBestOneRepMax(const QString &exercise) const;

private:
    QString m_dbPath;
    QString m_connectionName;
    QSqlDatabase m_db;
};
