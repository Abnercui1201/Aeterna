#ifndef OSCILLOSCOOPEMANAGER_H
#define OSCILLOSCOOPEMANAGER_H

#include <QObject>
#include <QThread>
#include <QQueue>
#include <QMutex>
#include <QTimer>
#include "IMotionEngine.h"

/**
 * @brief High-frequency data acquisition and queuing for the oscilloscope
 */
class OscilloscopeManager : public QThread {
    Q_OBJECT
public:
    OscilloscopeManager(QObject* parent = nullptr);
    ~OscilloscopeManager();

    void startCollection(int axisId, int intervalMs = 1);
    void stopCollection();

    /**
     * @brief Drain all accumulated samples from the queue (Thread-safe)
     * @return List of all samples since last drain
     */
    QList<AxisState> drainSamples();

protected:
    void run() override;

private:
    int m_axisId;
    int m_intervalMs;
    bool m_running;
    QQueue<AxisState> m_queue;
    QMutex m_mutex;
    const int MAX_QUEUE_SIZE = 50000;
};

#endif // OSCILLOSCOOPEMANAGER_H
