#include "OscilloscopeManager.h"
#include "ServiceBus.h"
#include <QDebug>

OscilloscopeManager::OscilloscopeManager(QObject* parent)
    : QThread(parent), m_axisId(0), m_intervalMs(1), m_running(false) {
}

OscilloscopeManager::~OscilloscopeManager() {
    stopCollection();
}

void OscilloscopeManager::startCollection(int axisId, int intervalMs) {
    m_axisId = axisId;
    m_intervalMs = intervalMs;
    m_running = true;
    start(QThread::HighPriority);
    qInfo() << "Oscilloscope DAQ started for axis:" << axisId << "Interval:" << intervalMs << "ms";
}

void OscilloscopeManager::stopCollection() {
    m_running = false;
    wait(); // Wait for thread to finish
    qInfo() << "Oscilloscope DAQ stopped.";
}

QList<AxisState> OscilloscopeManager::drainSamples() {
    QMutexLocker locker(&m_mutex);
    QList<AxisState> samples;
    while (!m_queue.isEmpty()) {
        samples.append(m_queue.dequeue());
    }
    return samples;
}

#include <QElapsedTimer>

const int MAX_QUEUE_SIZE = 10000; // Cap to 10s of data at 1kHz

void OscilloscopeManager::run() {
    QElapsedTimer timer;
    timer.start();
    qint64 nextNsecs = timer.nsecsElapsed();
    const qint64 intervalNsecs = m_intervalMs * 1000000;

    while (m_running) {
        IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
        if (engine && engine->isInitialized()) {
            AxisState state = engine->getAxisState(m_axisId);
            
            QMutexLocker locker(&m_mutex);
            if (m_queue.size() < MAX_QUEUE_SIZE) {
                m_queue.enqueue(state);
            }
        }
        
        // High-precision next-tick calculation
        nextNsecs += intervalNsecs;
        qint64 waitNsecs = nextNsecs - timer.nsecsElapsed();
        
        if (waitNsecs > 0) {
            if (waitNsecs > 2000000) { // If > 2ms, do a real sleep
                msleep(waitNsecs / 1000000 - 1);
            }
            // Busy-wait for sub-millisecond precision
            while (timer.nsecsElapsed() < nextNsecs && m_running) {
                QThread::yieldCurrentThread();
            }
        }
    }
}
