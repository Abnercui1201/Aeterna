#include "OscilloscopeWidget.h"
#include "qcustomplot.h"
#include <QVBoxLayout>
#include <QDateTime>

OscilloscopeWidget::OscilloscopeWidget(QWidget* parent)
    : QWidget(parent), m_manager(nullptr), m_refreshTimer(new QTimer(this)), m_startTime(0) {
    auto layout = new QVBoxLayout(this);
    m_plot = new QCustomPlot(this);
    layout->addWidget(m_plot);
    layout->setContentsMargins(0, 0, 0, 0);

    setupPlot();
    
    connect(m_refreshTimer, &QTimer::timeout, this, &OscilloscopeWidget::onRefreshTimer);
}

void OscilloscopeWidget::setupPlot() {
    m_plot->addGraph(); 
    m_plot->graph(0)->setPen(QPen(Qt::blue, 2));
    m_plot->graph(0)->setName("Axis Position");
    
    m_plot->xAxis->setLabel("Time (s)");
    m_plot->yAxis->setLabel("Units");
    
    m_plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    m_plot->legend->setVisible(true);
}

void OscilloscopeWidget::start(int axisId, int intervalMs) {
    if (m_manager) {
        m_manager->startCollection(axisId, intervalMs);
        m_startTime = QDateTime::currentMSecsSinceEpoch() / 1000.0;
        m_plot->graph(0)->data()->clear();
        m_refreshTimer->start(100); // 10 ms is too fast for UI, 100ms is standard
    }
}

void OscilloscopeWidget::stop() {
    if (m_manager) {
        m_manager->stopCollection();
    }
    m_refreshTimer->stop();
}

void OscilloscopeWidget::onRefreshTimer() {
    if (!m_manager) return;
    
    QList<AxisState> samples = m_manager->drainSamples();
    if (samples.isEmpty()) return;
    
    decimateAndAddData(samples);
    
    // Auto-scroll X axis to the latest point
    double lastTime = (samples.last().timestamp / 1000.0) - m_startTime;
    m_plot->xAxis->setRange(lastTime, 5, Qt::AlignRight); 
    m_plot->replot(QCustomPlot::rpQueuedReplot);
}

void OscilloscopeWidget::decimateAndAddData(const QList<AxisState>& samples) {
    int count = samples.size();
    int step = 1;
    
    // Performance Philosophy: If we have > 1000 points in 100ms (10kHz?), decimate!
    if (count > 1000) {
        step = count / 1000 + 1;
    }
    
    for (int i = 0; i < count; i += step) {
        const auto& s = samples[i];
        double t = (s.timestamp / 1000.0) - m_startTime;
        m_plot->graph(0)->addData(t, s.position);
    }
    
    // Safety: Remove very old points (e.g., > 100,000 points in memory)
    if (m_plot->graph(0)->data()->size() > 100000) {
        m_plot->graph(0)->data()->removeBefore( (samples.last().timestamp / 1000.0) - m_startTime - 60 ); // Keep 60 seconds
    }
}
