#include "stats_calculator.hpp"
#include <QMap>
#include <cmath>

double StatsCalculator::calculateVolume(double weight, int reps) {
    if (weight < 0.0 || reps <= 0) {
        return 0.0;
    }
    return weight * static_cast<double>(reps);
}

double StatsCalculator::calculateOneRepMax(double weight, int reps) {
    if (weight <= 0.0 || reps <= 0) {
        return 0.0;
    }
    if (reps == 1) {
        return weight;
    }
    // Формула Эпли: 1RM = weight * (1 + reps / 30.0)
    double raw = weight * (1.0 + static_cast<double>(reps) / 30.0);
    return std::round(raw * 100.0) / 100.0;
}

bool StatsCalculator::isNewRecord(double currentOneRm, double previousBestOneRm) {
    return currentOneRm > previousBestOneRm && currentOneRm > 0.0;
}

QJsonObject StatsCalculator::summarizeHistory(const QJsonArray &records) {
    double totalVolume = 0.0;
    int totalSets = records.size();
    QMap<QString, double> bestByExercise;

    for (const QJsonValue &val : records) {
        QJsonObject obj = val.toObject();
        QString exercise = obj.value("exercise").toString();
        double weight = obj.value("weight").toDouble();
        int reps = obj.value("reps").toInt();

        totalVolume += calculateVolume(weight, reps);
        double oneRm = calculateOneRepMax(weight, reps);
        if (oneRm > bestByExercise.value(exercise, 0.0)) {
            bestByExercise[exercise] = oneRm;
        }
    }

    QJsonArray prArray;
    for (auto it = bestByExercise.constBegin(); it != bestByExercise.constEnd(); ++it) {
        QJsonObject prObj;
        prObj["exercise"] = it.key();
        prObj["best_1rm"] = it.value();
        prArray.append(prObj);
    }

    QJsonObject summary;
    summary["total_sets"] = totalSets;
    summary["total_volume"] = std::round(totalVolume * 100.0) / 100.0;
    summary["records"] = prArray;
    return summary;
}
