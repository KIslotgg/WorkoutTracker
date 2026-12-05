#pragma once
#include <QMainWindow>
#include <QTcpSocket>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include <QtCharts/QChartView>
#include <QtCharts/QSplineSeries>
#include <QtCharts/QValueAxis>

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onConnected();
    void onReadyRead();
    void onAddWorkoutClicked();
    void onRefreshClicked();

private:
    void setupUi();
    void applyStyles();
    void sendCommand(const QJsonObject &obj);
    void handleResponse(const QJsonObject &resp);
    void updateHistoryView(const QJsonArray &records, const QJsonObject &summary);

    QTcpSocket *m_socket;
    QByteArray m_buffer;

    QComboBox *m_exerciseCombo;
    QDoubleSpinBox *m_weightSpin;
    QSpinBox *m_repsSpin;
    QPushButton *m_addButton;
    QPushButton *m_refreshButton;
    QLabel *m_statusLabel;
    QLabel *m_setsValueLabel;
    QLabel *m_volumeValueLabel;
    QLabel *m_bestRmValueLabel;

    QTableWidget *m_historyTable;
    QTableWidget *m_recordsTable;

    QSplineSeries *m_oneRmSeries;
    QSplineSeries *m_volumeSeries;
    QValueAxis *m_axisX;
    QValueAxis *m_axisY;
};
