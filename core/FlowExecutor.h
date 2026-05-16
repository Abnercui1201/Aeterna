#ifndef FLOWEXECUTOR_H
#define FLOWEXECUTOR_H

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QTimer>
#include <atomic>
#include <functional>
#include "core/FlowCompiler.h"
#include "core/FlowGraph.h"
#include "core/PackMLStateMachine.h"
#include "core/StationStateManager.h"
#include "core/SPSCRingBuffer.h"

struct FlowExecutionStatus {
    bool running = false;
    int currentStepIndex = -1;
    int totalSteps = 0;
    QString flowName;
    QString errorMessage;
    int64_t startedAt = 0;
};

using MotionStepHandler = std::function<void(const CompiledFlowStep&)>;
using WaitConditionHandler = std::function<bool(const CompiledFlowStep&)>;
using IOHandler = std::function<void(const CompiledFlowStep&)>;
using FlowCompletedHandler = std::function<void(bool success, const QString& error)>;

class FlowExecutor : public QObject {
    Q_OBJECT
public:
    explicit FlowExecutor(QObject* parent = nullptr)
        : QObject(parent)
        , m_workerThread(nullptr) {
    }

    ~FlowExecutor() { stop(); }

    void setMotionHandler(MotionStepHandler handler) { m_motionHandler = handler; }
    void setWaitHandler(WaitConditionHandler handler) { m_waitHandler = handler; }
    void setIOHandler(IOHandler handler) { m_ioHandler = handler; }
    void setCompletedHandler(FlowCompletedHandler handler) { m_completedHandler = handler; }

    void setStationManager(StationStateManager* mgr) { m_stationMgr = mgr; }

    bool loadFlow(const CompiledFlow& flow) {
        QMutexLocker locker(&m_mutex);
        if (m_running.load()) return false;
        m_compiledFlow = flow;
        m_currentStepIdx.store(-1);
        m_abortRequested.store(false);
        m_pauseRequested.store(false);
        return true;
    }

    const CompiledFlow& currentFlow() const { return m_compiledFlow; }

    bool start() {
        QMutexLocker locker(&m_mutex);
        if (m_running.load()) return false;
        if (m_compiledFlow.steps.isEmpty()) return false;

        if (m_stationMgr) {
            m_stationMgr->sendCommand(PackMLCommand::Start);
        }

        m_running.store(true);
        m_abortRequested.store(false);
        m_pauseRequested.store(false);
        m_currentStepIdx.store(0);

        m_workerThread = QThread::create([this]() { executeLoop(); });
        m_workerThread->start();
        return true;
    }

    void requestPause() {
        m_pauseRequested.store(true);
        if (m_stationMgr) {
            m_stationMgr->sendCommand(PackMLCommand::Suspend);
        }
    }

    void requestResume() {
        m_pauseRequested.store(false);
        m_pauseCondition.wakeAll();
        if (m_stationMgr) {
            m_stationMgr->sendCommand(PackMLCommand::Unsuspend);
        }
    }

    void requestStop() {
        m_abortRequested.store(true);
        m_pauseCondition.wakeAll();
        if (m_stationMgr) {
            m_stationMgr->sendCommand(PackMLCommand::Stop);
        }
    }

    void requestAbort() {
        m_abortRequested.store(true);
        m_pauseCondition.wakeAll();
        if (m_stationMgr) {
            m_stationMgr->sendCommand(PackMLCommand::Abort);
        }
    }

    void stop() {
        m_abortRequested.store(true);
        m_running.store(false);
        m_pauseCondition.wakeAll();
        if (m_workerThread) {
            m_workerThread->quit();
            m_workerThread->wait(5000);
            delete m_workerThread;
            m_workerThread = nullptr;
        }
    }

    FlowExecutionStatus status() const {
        FlowExecutionStatus s;
        s.running = m_running.load();
        s.currentStepIndex = m_currentStepIdx.load();
        s.totalSteps = m_compiledFlow.steps.size();
        s.flowName = m_compiledFlow.name;
        return s;
    }

    bool isRunning() const { return m_running.load(); }
    bool isPaused() const { return m_pauseRequested.load(); }

signals:
    void stepStarted(int stepIndex, const QString& stepName);
    void stepCompleted(int stepIndex, const QString& stepName);
    void flowProgressChanged(int currentStep, int totalSteps);
    void flowCompleted(bool success, const QString& error);
    void executionPaused();
    void executionResumed();

private:
    void executeLoop() {
        bool success = true;
        QString errorMsg;

        int totalSteps = m_compiledFlow.steps.size();

        for (int i = 0; i < totalSteps; i++) {
            if (m_abortRequested.load()) {
                success = false;
                errorMsg = "Aborted by user";
                break;
            }

            while (m_pauseRequested.load() && !m_abortRequested.load()) {
                emit executionPaused();
                QMutexLocker locker(&m_pauseMutex);
                m_pauseCondition.wait(&m_pauseMutex, 100);
            }

            if (m_abortRequested.load()) {
                success = false;
                errorMsg = "Aborted during pause";
                break;
            }

            m_currentStepIdx.store(i);
            const CompiledFlowStep& step = m_compiledFlow.steps[i];

            if (m_stationMgr) {
                m_stationMgr->setExecutingNodeIndex(i);
            }

            emit stepStarted(i, step.caption);
            emit flowProgressChanged(i, totalSteps);

            bool stepOk = executeStep(step);

            if (!stepOk) {
                success = false;
                errorMsg = QString("Step [%1] failed: %2").arg(step.caption, step.nodeType);
                break;
            }

            emit stepCompleted(i, step.caption);

            if (m_stationMgr && m_stationMgr->getState() == PackMLState::Suspended) {
            }
        }

        m_running.store(false);

        if (m_stationMgr) {
            if (success) {
                m_stationMgr->setExecutingNodeIndex(-1);
            } else {
                m_stationMgr->sendCommand(PackMLCommand::Stop);
            }
        }

        emit flowCompleted(success, errorMsg);
        if (m_completedHandler) {
            m_completedHandler(success, errorMsg);
        }
    }

    bool executeStep(const CompiledFlowStep& step) {
        if (step.nodeType == "WaitCondition" || step.nodeType == "WaitInput") {
            if (m_waitHandler) {
                bool conditionMet = false;
                int elapsedMs = 0;
                const int pollInterval = 10;

                while (!conditionMet && !m_abortRequested.load()) {
                    conditionMet = m_waitHandler(step);
                    if (!conditionMet) {
                        QThread::msleep(pollInterval);
                        elapsedMs += pollInterval;
                        if (step.timeoutMs > 0 && elapsedMs >= step.timeoutMs) {
                            return false;
                        }
                    }
                }
                return conditionMet && !m_abortRequested.load();
            }
            return false;
        }

        if (step.nodeType == "IOOutput" || step.nodeType == "SetOutput") {
            if (m_ioHandler) {
                m_ioHandler(step);
                return true;
            }
            return false;
        }

        if (m_motionHandler) {
            m_motionHandler(step);
            return true;
        }

        return false;
    }

    MotionStepHandler m_motionHandler;
    WaitConditionHandler m_waitHandler;
    IOHandler m_ioHandler;
    FlowCompletedHandler m_completedHandler;
    StationStateManager* m_stationMgr = nullptr;

    CompiledFlow m_compiledFlow;
    QThread* m_workerThread;
    QMutex m_mutex;
    QMutex m_pauseMutex;
    QWaitCondition m_pauseCondition;

    std::atomic<bool> m_running{false};
    std::atomic<bool> m_abortRequested{false};
    std::atomic<bool> m_pauseRequested{false};
    std::atomic<int> m_currentStepIdx{-1};
};

#endif