#include "workout_storage.hpp"
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonObject>
#include <QUuid>
#include <QVariant>

WorkoutStorage::WorkoutStorage(const QString &dbPath)
    : m_dbPath(dbPath),
      m_connectionName("conn_" + QUuid::createUuid().toString(QUuid::WithoutBraces)) {}

WorkoutStorage::~WorkoutStorage() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool WorkoutStorage::open() {
    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(m_dbPath);
    if (!m_db.open()) {
        return false;
    }
    QSqlQuery query(m_db);
    return query.exec(
        "CREATE TABLE IF NOT EXISTS workouts ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, "
        "exercise TEXT NOT NULL, "
        "weight REAL NOT NULL, "
        "reps INTEGER NOT NULL, "
        "one_rm REAL NOT NULL, "
        "volume REAL NOT NULL)"
    );
}

bool WorkoutStorage::addWorkout(const QString &exercise, double weight, int reps, double oneRm, double volume) {
    if (exercise.trimmed().isEmpty() || weight <= 0.0 || reps <= 0) {
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO workouts (exercise, weight, reps, one_rm, volume) "
        "VALUES (:exercise, :weight, :reps, :one_rm, :volume)"
    );
    query.bindValue(":exercise", exercise.trimmed());
    query.bindValue(":weight", weight);
    query.bindValue(":reps", reps);
    query.bindValue(":one_rm", oneRm);
    query.bindValue(":volume", volume);
    return query.exec();
}

QJsonArray WorkoutStorage::fetchHistory(int limit) const {
    QJsonArray list;
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT id, created_at, exercise, weight, reps, one_rm, volume FROM ("
        "SELECT id, created_at, exercise, weight, reps, one_rm, volume "
        "FROM workouts ORDER BY id DESC LIMIT :limit) ORDER BY id ASC"
    );
    query.bindValue(":limit", limit);
    if (!query.exec()) {
        return list;
    }
    while (query.next()) {
        QJsonObject item;
        item["id"] = query.value(0).toInt();
        item["created_at"] = query.value(1).toString();
        item["exercise"] = query.value(2).toString();
        item["weight"] = query.value(3).toDouble();
        item["reps"] = query.value(4).toInt();
        item["one_rm"] = query.value(5).toDouble();
        item["volume"] = query.value(6).toDouble();
        list.append(item);
    }
    return list;
}

double WorkoutStorage::getBestOneRepMax(const QString &exercise) const {
    QSqlQuery query(m_db);
    query.prepare("SELECT MAX(one_rm) FROM workouts WHERE exercise = :exercise");
    query.bindValue(":exercise", exercise.trimmed());
    if (query.exec() && query.next()) {
        return query.value(0).toDouble();
    }
    return 0.0;
}
