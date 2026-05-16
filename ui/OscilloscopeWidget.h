#ifndef OSCILLOSCOPEWIDGET_H
#define OSCILLOSCOPEWIDGET_H

#include <QWidget>
#include <QTimer>
#include "OscilloscopeManager.h"

// 前置声明QCustomPlot，避免在头文件中包含qcustomplot.h导致编译内存膨胀
class QCustomPlot;

/**
 * @brief Widget for real-time oscilloscope visualization using QCustomPlot
 */
class OscilloscopeWidget : public QWidget {
    Q_OBJECT
public:
    explicit OscilloscopeWidget(QWidget* parent = nullptr);
    void setManager(OscilloscopeManager* manager) { m_manager = manager; }
    QCustomPlot* plot() const { return m_plot; }

    void start(int axisId, int intervalMs = 1);
    void stop();

private slots:
    void onRefreshTimer();

private:
    void setupPlot();
    void decimateAndAddData(const QList<AxisState>& samples);

    QCustomPlot* m_plot;
    OscilloscopeManager* m_manager;
    QTimer* m_refreshTimer;
    int m_currentAxisId = 0;
    double m_startTime = 0;
};

#endif // OSCILLOSCOPEWIDGET_H
