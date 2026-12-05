#include <QCoreApplication>
#include <QDebug>
#include "workout_server.hpp"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    WorkoutServer server("workouts.db");
    const quint16 port = 45455;
    if (!server.start(port)) {
        qCritical() << "Ошибка запуска сервера на порту" << port;
        return 1;
    }
    qInfo() << "WorkoutServer запущен на порту" << port;
    return app.exec();
}
