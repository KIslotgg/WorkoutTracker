#include "mainwindow.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QHeaderView>
#include <QTabWidget>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QPen>
#include <QtCharts/QChart>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_socket(new QTcpSocket(this)) {
    setupUi();
    applyStyles();

    connect(m_socket, &QTcpSocket::connected, this, &MainWindow::onConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, [this]() {
        m_statusLabel->setText("● Ошибка подключения: " + m_socket->errorString());
        m_statusLabel->setStyleSheet("color: #DC2626; font-weight: 600;");
    });

    m_socket->connectToHost("127.0.0.1", 45455);
}

void MainWindow::setupUi() {
    setWindowTitle("WorkoutTracker — Учет тренировок и достижений");
    resize(1040, 700);

    QWidget *central = new QWidget(this);
    central->setObjectName("centralWidget");
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(20, 18, 20, 14);
    mainLayout->setSpacing(14);

    // Заголовок приложения
    QLabel *headerTitle = new QLabel("Дневник силовых тренировок и прогресса", central);
    headerTitle->setObjectName("headerTitle");
    mainLayout->addWidget(headerTitle);

    // Карточка добавления подхода
    QFrame *inputCard = new QFrame(central);
    inputCard->setObjectName("card");
    QHBoxLayout *inputLayout = new QHBoxLayout(inputCard);
    inputLayout->setContentsMargins(16, 14, 16, 14);
    inputLayout->setSpacing(12);

    m_exerciseCombo = new QComboBox(inputCard);
    m_exerciseCombo->setEditable(true);
    m_exerciseCombo->setMinimumWidth(250);
    m_exerciseCombo->addItems({
        "Жим штанги лежа",
        "Приседания со штангой",
        "Становая тяга",
        "Армейский жим стоя",
        "Сгибания на бицепс со штангой"
    });

    m_weightSpin = new QDoubleSpinBox(inputCard);
    m_weightSpin->setRange(1.0, 500.0);
    m_weightSpin->setValue(80.0);
    m_weightSpin->setSingleStep(2.5);
    m_weightSpin->setSuffix(" кг");

    m_repsSpin = new QSpinBox(inputCard);
    m_repsSpin->setRange(1, 100);
    m_repsSpin->setValue(8);
    m_repsSpin->setSuffix(" повт.");

    m_addButton = new QPushButton("+ Записать подход", inputCard);
    m_addButton->setObjectName("primaryBtn");
    m_addButton->setCursor(Qt::PointingHandCursor);

    m_refreshButton = new QPushButton("Обновить", inputCard);
    m_refreshButton->setObjectName("secondaryBtn");
    m_refreshButton->setCursor(Qt::PointingHandCursor);

    inputLayout->addWidget(new QLabel("Упражнение:", inputCard));
    inputLayout->addWidget(m_exerciseCombo, 1);
    inputLayout->addWidget(new QLabel("Вес:", inputCard));
    inputLayout->addWidget(m_weightSpin);
    inputLayout->addWidget(new QLabel("Повторы:", inputCard));
    inputLayout->addWidget(m_repsSpin);
    inputLayout->addWidget(m_addButton);
    inputLayout->addWidget(m_refreshButton);

    mainLayout->addWidget(inputCard);

    // Ряд KPI-карточек со статистикой
    QHBoxLayout *kpiLayout = new QHBoxLayout();
    kpiLayout->setSpacing(14);

    auto makeKpiCard = [central](const QString &caption, QLabel *&valueLabel) {
        QFrame *card = new QFrame(central);
        card->setObjectName("kpiCard");
        QVBoxLayout *v = new QVBoxLayout(card);
        v->setContentsMargins(16, 12, 16, 12);
        v->setSpacing(4);
        QLabel *cap = new QLabel(caption, card);
        cap->setObjectName("kpiCaption");
        valueLabel = new QLabel("0", card);
        valueLabel->setObjectName("kpiValue");
        v->addWidget(cap);
        v->addWidget(valueLabel);
        return card;
    };

    kpiLayout->addWidget(makeKpiCard("ВСЕГО ПОДХОДОВ", m_setsValueLabel));
    kpiLayout->addWidget(makeKpiCard("ОБЩИЙ ТОННАЖ", m_volumeValueLabel));
    kpiLayout->addWidget(makeKpiCard("МАКСИМАЛЬНЫЙ 1ПМ", m_bestRmValueLabel));
    m_volumeValueLabel->setText("0.0 кг");
    m_bestRmValueLabel->setText("0.0 кг");

    mainLayout->addLayout(kpiLayout);

    // Вкладки: Журнал, График прогресса, Личные рекорды
    QTabWidget *tabs = new QTabWidget(central);

    // Вкладка 1: Журнал тренировок
    m_historyTable = new QTableWidget(0, 6, tabs);
    m_historyTable->setHorizontalHeaderLabels({"#", "Дата и время", "Упражнение", "Вес (кг)", "Повторы", "Расч. 1ПМ (кг)"});
    m_historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_historyTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->setAlternatingRowColors(true);
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabs->addTab(m_historyTable, "Журнал тренировок");

    // Вкладка 2: График прогресса (Qt Charts)
    m_oneRmSeries = new QSplineSeries();
    m_oneRmSeries->setName("Расчетный 1ПМ (кг)");
    QPen pen1(QColor("#2563EB"));
    pen1.setWidth(3);
    m_oneRmSeries->setPen(pen1);

    m_volumeSeries = new QSplineSeries();
    m_volumeSeries->setName("Тоннаж подхода (кг)");
    QPen pen2(QColor("#10B981"));
    pen2.setWidth(3);
    m_volumeSeries->setPen(pen2);

    QChart *chart = new QChart();
    chart->addSeries(m_oneRmSeries);
    chart->addSeries(m_volumeSeries);
    chart->setTitle("Динамика силовых показателей и тоннажа");
    QFont titleFont = chart->titleFont();
    titleFont.setPointSize(11);
    titleFont.setBold(true);
    chart->setTitleFont(titleFont);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setBackgroundRoundness(8);

    m_axisX = new QValueAxis();
    m_axisX->setTitleText("Номер подхода");
    m_axisX->setLabelFormat("%d");
    m_axisX->setRange(1, 10);
    chart->addAxis(m_axisX, Qt::AlignBottom);

    m_axisY = new QValueAxis();
    m_axisY->setTitleText("Нагрузка (кг)");
    m_axisY->setRange(0, 200);
    chart->addAxis(m_axisY, Qt::AlignLeft);

    m_oneRmSeries->attachAxis(m_axisX);
    m_oneRmSeries->attachAxis(m_axisY);
    m_volumeSeries->attachAxis(m_axisX);
    m_volumeSeries->attachAxis(m_axisY);

    QChartView *chartView = new QChartView(chart, tabs);
    chartView->setRenderHint(QPainter::Antialiasing);
    tabs->addTab(chartView, "График прогресса");

    // Вкладка 3: Личные рекорды (PR)
    m_recordsTable = new QTableWidget(0, 2, tabs);
    m_recordsTable->setHorizontalHeaderLabels({"Упражнение", "Лучший расчетный 1ПМ (кг)"});
    m_recordsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_recordsTable->verticalHeader()->setVisible(false);
    m_recordsTable->setAlternatingRowColors(true);
    m_recordsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_recordsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabs->addTab(m_recordsTable, "Личные рекорды (PR)");

    mainLayout->addWidget(tabs, 1);

    m_statusLabel = new QLabel("● Подключение к серверу...", central);
    m_statusLabel->setObjectName("statusLabel");
    mainLayout->addWidget(m_statusLabel);

    setCentralWidget(central);

    connect(m_addButton, &QPushButton::clicked, this, &MainWindow::onAddWorkoutClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &MainWindow::onRefreshClicked);
}

void MainWindow::applyStyles() {
    setStyleSheet(R"(
        QWidget#centralWidget {
            background-color: #F1F5F9;
            font-family: "Segoe UI", "Ubuntu", sans-serif;
            font-size: 13px;
            color: #1E293B;
        }
        QLabel#headerTitle {
            font-size: 19px;
            font-weight: 700;
            color: #0F172A;
            padding-bottom: 2px;
        }
        QFrame#card, QFrame#kpiCard {
            background-color: #FFFFFF;
            border: 1px solid #E2E8F0;
            border-radius: 10px;
        }
        QLabel#kpiCaption {
            font-size: 11px;
            font-weight: 700;
            color: #64748B;
            letter-spacing: 0.5px;
        }
        QLabel#kpiValue {
            font-size: 20px;
            font-weight: 700;
            color: #2563EB;
        }
        QComboBox, QDoubleSpinBox, QSpinBox {
            background-color: #F8FAFC;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 6px 10px;
            min-height: 22px;
            color: #0F172A;
        }
        QComboBox:focus, QDoubleSpinBox:focus, QSpinBox:focus {
            border: 1px solid #2563EB;
            background-color: #FFFFFF;
        }
        QPushButton#primaryBtn {
            background-color: #2563EB;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 16px;
            font-weight: 600;
        }
        QPushButton#primaryBtn:hover {
            background-color: #1D4ED8;
        }
        QPushButton#primaryBtn:pressed {
            background-color: #1E40AF;
        }
        QPushButton#secondaryBtn {
            background-color: #FFFFFF;
            color: #334155;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 8px 14px;
            font-weight: 600;
        }
        QPushButton#secondaryBtn:hover {
            background-color: #F8FAFC;
            border-color: #94A3B8;
        }
        QTabWidget::pane {
            background-color: #FFFFFF;
            border: 1px solid #E2E8F0;
            border-radius: 10px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #E2E8F0;
            color: #475569;
            padding: 8px 18px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #FFFFFF;
            color: #2563EB;
            border: 1px solid #E2E8F0;
            border-bottom-color: #FFFFFF;
        }
        QTableWidget {
            background-color: #FFFFFF;
            alternate-background-color: #F8FAFC;
            border: none;
            gridline-color: #E2E8F0;
            selection-background-color: #DBEAFE;
            selection-color: #1E3A8A;
        }
        QTableWidget::item {
            padding: 6px 10px;
        }
        QHeaderView::section {
            background-color: #F8FAFC;
            color: #475569;
            font-weight: 700;
            border: none;
            border-bottom: 2px solid #E2E8F0;
            padding: 8px 10px;
        }
        QLabel#statusLabel {
            color: #059669;
            font-weight: 600;
            font-size: 12px;
        }
    )");
}

void MainWindow::onConnected() {
    m_statusLabel->setText("● Подключено к WorkoutServer (127.0.0.1:45455)");
    m_statusLabel->setStyleSheet("color: #059669; font-weight: 600;");
    sendCommand({{"command", "exercises"}});
    sendCommand({{"command", "history"}});
}

void MainWindow::onAddWorkoutClicked() {
    QString ex = m_exerciseCombo->currentText().trimmed();
    if (ex.isEmpty()) {
        QMessageBox::warning(this, "Ошибка ввода", "Укажите название упражнения.");
        return;
    }
    QJsonObject req;
    req["command"] = "add_workout";
    req["exercise"] = ex;
    req["weight"] = m_weightSpin->value();
    req["reps"] = m_repsSpin->value();
    sendCommand(req);
}

void MainWindow::onRefreshClicked() {
    if (m_socket->state() == QAbstractSocket::UnconnectedState) {
        m_socket->connectToHost("127.0.0.1", 45455);
        return;
    }
    sendCommand({{"command", "history"}});
}

void MainWindow::sendCommand(const QJsonObject &obj) {
    if (m_socket->state() != QAbstractSocket::ConnectedState) {
        m_statusLabel->setText("● Нет соединения с сервером");
        m_statusLabel->setStyleSheet("color: #DC2626; font-weight: 600;");
        return;
    }
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
    m_socket->write(data);
    m_socket->flush();
}

void MainWindow::onReadyRead() {
    m_buffer += m_socket->readAll();
    int idx;
    while ((idx = m_buffer.indexOf('\n')) != -1) {
        QByteArray line = m_buffer.left(idx).trimmed();
        m_buffer.remove(0, idx + 1);
        QJsonDocument doc = QJsonDocument::fromJson(line);
        if (doc.isObject()) {
            handleResponse(doc.object());
        }
    }
}

void MainWindow::handleResponse(const QJsonObject &resp) {
    if (resp.contains("error")) {
        m_statusLabel->setText("● Ошибка сервера: " + resp.value("error").toString());
        return;
    }
    QString type = resp.value("type").toString();
    if (type == "exercises") {
        QString current = m_exerciseCombo->currentText();
        m_exerciseCombo->clear();
        QJsonArray items = resp.value("items").toArray();
        for (const QJsonValue &v : items) {
            m_exerciseCombo->addItem(v.toObject().value("name").toString());
        }
        if (!current.isEmpty()) {
            m_exerciseCombo->setCurrentText(current);
        }
        QString src = resp.value("source").toString();
        m_statusLabel->setText("● Подключено | Справочник упражнений загружен (" + src + ")");
    } else if (type == "workout_added") {
        bool isRecord = resp.value("is_record").toBool();
        double oneRm = resp.value("one_rm").toDouble();
        if (isRecord) {
            QMessageBox::information(this, "Новый личный рекорд!",
                                     QString("Установлен новый рекорд в упражнении «%1»!\nРасчетный 1ПМ: %2 кг")
                                         .arg(resp.value("exercise").toString())
                                         .arg(oneRm));
        }
        sendCommand({{"command", "history"}});
    } else if (type == "history") {
        updateHistoryView(resp.value("records").toArray(), resp.value("summary").toObject());
    }
}

void MainWindow::updateHistoryView(const QJsonArray &records, const QJsonObject &summary) {
    m_historyTable->setRowCount(0);
    m_oneRmSeries->clear();
    m_volumeSeries->clear();

    double maxY = 100.0;
    int idx = 1;
    for (const QJsonValue &val : records) {
        QJsonObject r = val.toObject();
        int row = m_historyTable->rowCount();
        m_historyTable->insertRow(row);
        m_historyTable->setItem(row, 0, new QTableWidgetItem(QString::number(r.value("id").toInt())));
        m_historyTable->setItem(row, 1, new QTableWidgetItem(r.value("created_at").toString()));
        m_historyTable->setItem(row, 2, new QTableWidgetItem(r.value("exercise").toString()));
        m_historyTable->setItem(row, 3, new QTableWidgetItem(QString::number(r.value("weight").toDouble(), 'f', 1)));
        m_historyTable->setItem(row, 4, new QTableWidgetItem(QString::number(r.value("reps").toInt())));
        double oneRm = r.value("one_rm").toDouble();
        double vol = r.value("volume").toDouble();
        m_historyTable->setItem(row, 5, new QTableWidgetItem(QString::number(oneRm, 'f', 1)));

        m_oneRmSeries->append(idx, oneRm);
        m_volumeSeries->append(idx, vol);
        if (oneRm > maxY) maxY = oneRm;
        if (vol > maxY) maxY = vol;
        idx++;
    }

    m_axisX->setRange(1, qMax(2, idx - 1));
    m_axisY->setRange(0, maxY * 1.15);

    int totalSets = summary.value("total_sets").toInt();
    double totalVol = summary.value("total_volume").toDouble();
    m_setsValueLabel->setText(QString::number(totalSets));
    m_volumeValueLabel->setText(QString::number(totalVol, 'f', 1) + " кг");

    m_recordsTable->setRowCount(0);
    double globalBest = 0.0;
    QJsonArray prList = summary.value("records").toArray();
    for (const QJsonValue &val : prList) {
        QJsonObject pr = val.toObject();
        double best = pr.value("best_1rm").toDouble();
        if (best > globalBest) globalBest = best;
        int row = m_recordsTable->rowCount();
        m_recordsTable->insertRow(row);
        m_recordsTable->setItem(row, 0, new QTableWidgetItem(pr.value("exercise").toString()));
        m_recordsTable->setItem(row, 1, new QTableWidgetItem(QString::number(best, 'f', 2)));
    }
    m_bestRmValueLabel->setText(QString::number(globalBest, 'f', 1) + " кг");
}
