#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

class StatsCalculator {
public:
    static double calculateVolume(double weight, int reps);
    static double calculateOneRepMax(double weight, int reps);
    static bool isNewRecord(double currentOneRm, double previousBestOneRm);
    static QJsonObject summarizeHistory(const QJsonArray &records);
};
