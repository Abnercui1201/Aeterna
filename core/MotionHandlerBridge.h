#ifndef MOTIONHANDLERBRIDGE_H
#define MOTIONHANDLERBRIDGE_H

#include <QObject>
#include <QThread>
#include <QTimer>
#include <QElapsedTimer>
#include <QtMath>
#include <atomic>
#include "core/FlowCompiler.h"
#include "core/AlarmManager.h"
#include "core/TrajectoryPlanner.h"
#include "shared/IMotionEngine.h"

class MotionHandlerBridge : public QObject {
    Q_OBJECT
public:
    explicit MotionHandlerBridge(
        IMotionEngine* engine,
        AlarmManager* alarmMgr,
        QObject* parent = nullptr)
        : QObject(parent), m_engine(engine), m_alarmMgr(alarmMgr) {
    }

    void setEngine(IMotionEngine* engine) { m_engine = engine; }

    bool isSimulationMode() const { return m_engine == nullptr; }

    TrajectoryConstraints getDefaultConstraints() const {
        TrajectoryConstraints c;
        c.maxVelocity = m_defaultMaxVel;
        c.maxAcceleration = m_defaultMaxAcc;
        c.maxJerk = m_defaultMaxJerk;
        c.cycleTime = 0.001;
        return c;
    }

    void setDefaultVelocity(double v) { m_defaultMaxVel = v; }
    void setDefaultAcceleration(double a) { m_defaultMaxAcc = a; }
    void setDefaultJerk(double j) { m_defaultMaxJerk = j; }

    void handleMotionStep(const CompiledFlowStep& step) {
        if (isSimulationMode()) {
            handleSimulationStep(step);
        } else {
            handleHardwareStep(step);
        }
    }

    bool handleWaitCondition(const CompiledFlowStep& step) {
        if (isSimulationMode()) {
            return handleSimulationWait(step);
        }
        if (!m_engine) return false;

        int axis = step.parameters.value("axis", 0).toInt();
        QString condition = step.parameters.value("condition", "").toString();
        double targetVal = step.parameters.value("targetValue", 0).toDouble();
        AxisState state = m_engine->getAxisState(axis);

        if (condition == "position_reached") {
            double tol = step.parameters.value("tolerance", 0.01).toDouble();
            return qAbs(state.position - targetVal) <= tol;
        }
        if (condition == "stopped") return !state.isMoving;
        if (condition == "enabled") return state.isServoOn;
        if (condition == "alarm_clear") return !state.isAlarm;
        return false;
    }

    void handleIOOutput(const CompiledFlowStep& step) {
        (void)step;
    }

    const TrajectoryResult& lastTrajectory() const { return m_lastTrajectory; }
    const TrajectoryResult& lastSimulationTrajectory() const { return m_simTrajectory; }

    int lastSimAxis() const { return m_simAxis; }
    double currentSimPosition() const { return m_simPos.load(); }
    double currentSimVelocity() const { return m_simVel.load(); }
    double currentSimAcceleration() const { return m_simAcc.load(); }
    double currentSimJerk() const { return m_simJerk.load(); }

signals:
    void simulationTrajectoryGenerated(int axis, const TrajectoryResult& result);
    void simulationStateUpdated(int axis, double pos, double vel, double acc, double jerk, double time);
    void simulationMotionCompleted(int axis, double finalPos);

private:
    void handleHardwareStep(const CompiledFlowStep& step) {
        if (!m_engine) return;

        int axis = step.parameters.value("axis", 0).toInt();
        double vel = step.parameters.value("velocity", 10).toDouble();
        double targetPos = step.parameters.value("targetPos", 0).toDouble();

        if (step.nodeType == "MoveAbs") {
            m_engine->moveAbs(axis, targetPos, vel);
        } else if (step.nodeType == "MoveRel") {
            m_engine->moveRel(axis, targetPos, vel);
        } else if (step.nodeType == "Jog") {
            double dir = step.parameters.value("direction", 1).toDouble();
            m_engine->moveJog(axis, dir > 0 ? 0 : 1, vel);
        } else if (step.nodeType == "Homing") {
            int mode = step.parameters.value("homeMode", 0).toInt();
            QVariantMap homeParams;
            homeParams["mode"] = mode;
            m_engine->setHomingParams(axis, homeParams);
            m_engine->home(axis);
        }

        waitForHardwareMotionDone(axis);
    }

    void handleSimulationStep(const CompiledFlowStep& step) {
        int axis = step.parameters.value("axis", 0).toInt();
        QString nodeType = step.nodeType;
        double targetPos = step.parameters.value("targetPos", 0).toDouble();
        double vel = step.parameters.value("velocity", m_defaultMaxVel).toDouble();
        double accel = step.parameters.value("accel", m_defaultMaxAcc).toDouble();
        double jerk = step.parameters.value("jerk", m_defaultMaxJerk).toDouble();

        TrajectoryConstraints constraints;
        constraints.maxVelocity = vel;
        constraints.maxAcceleration = accel;
        constraints.maxJerk = jerk;
        constraints.cycleTime = 0.001;

        m_simAxis = axis;
        double startPos = m_simPositions.value(axis, 0.0);
        double endPos;

        if (nodeType == "MoveAbs") {
            endPos = targetPos;
        } else if (nodeType == "MoveRel") {
            endPos = startPos + targetPos;
        } else if (nodeType == "Jog") {
            double dir = step.parameters.value("direction", 1).toDouble();
            double jogDist = vel * 5.0;
            endPos = startPos + dir * jogDist;
        } else if (nodeType == "Homing") {
            endPos = 0.0;
        } else {
            endPos = startPos;
        }

        m_simTrajectory = TrajectoryPlanner::generateSevenSegmentTrajectory(
            startPos, endPos, 0.0, 0.0, constraints, 0.002);

        if (!m_simTrajectory.isValid) {
            m_simPositions[axis] = endPos;
            return;
        }

        emit simulationTrajectoryGenerated(axis, m_simTrajectory);

        double totalTime = m_simTrajectory.params.totalTime;
        int nPoints = m_simTrajectory.points.size();

        QElapsedTimer timer;
        timer.start();

        for (int i = 0; i < nPoints; i++) {
            const MotionPoint& pt = m_simTrajectory.points[i];

            qint64 targetElapsed = static_cast<qint64>(pt.time * 1000.0);
            qint64 elapsed = timer.elapsed();
            qint64 remaining = targetElapsed - elapsed;
            if (remaining > 0) {
                QThread::msleep(static_cast<unsigned long>(remaining));
            }

            m_simPos.store(pt.position);
            m_simVel.store(pt.velocity);
            m_simAcc.store(pt.acceleration);
            m_simJerk.store(pt.jerk);

            emit simulationStateUpdated(axis, pt.position, pt.velocity,
                                        pt.acceleration, pt.jerk, pt.time);
        }

        m_simPositions[axis] = endPos;
        m_lastTrajectory = m_simTrajectory;

        emit simulationMotionCompleted(axis, endPos);
    }

    bool handleSimulationWait(const CompiledFlowStep& step) {
        QString condition = step.parameters.value("condition", "").toString();
        double targetVal = step.parameters.value("targetValue", 0).toDouble();

        if (condition == "position_reached") {
            double tol = step.parameters.value("tolerance", 0.01).toDouble();
            return qAbs(m_simPos.load() - targetVal) <= tol;
        }
        if (condition == "stopped") {
            return qAbs(m_simVel.load()) < 1e-6;
        }
        return false;
    }

    void waitForHardwareMotionDone(int axis) {
        if (!m_engine) return;
        int timeoutLoops = 0;
        const int maxLoops = 30000;
        AxisState state = m_engine->getAxisState(axis);
        while (state.isMoving && timeoutLoops < maxLoops) {
            QThread::msleep(1);
            timeoutLoops++;
            state = m_engine->getAxisState(axis);
        }
    }

    IMotionEngine* m_engine = nullptr;
    AlarmManager* m_alarmMgr = nullptr;

    double m_defaultMaxVel = 100.0;
    double m_defaultMaxAcc = 200.0;
    double m_defaultMaxJerk = 500.0;

    TrajectoryResult m_lastTrajectory;
    TrajectoryResult m_simTrajectory;
    int m_simAxis = 0;
    QMap<int, double> m_simPositions;
    std::atomic<double> m_simPos{0.0};
    std::atomic<double> m_simVel{0.0};
    std::atomic<double> m_simAcc{0.0};
    std::atomic<double> m_simJerk{0.0};
};

#endif