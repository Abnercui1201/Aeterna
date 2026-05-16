#ifndef SIMULATIONENGINE_H
#define SIMULATIONENGINE_H

#include <QObject>
#include <QThread>
#include <QElapsedTimer>
#include <QCoreApplication>
#include <QMap>
#include <atomic>
#include "shared/IMotionEngine.h"
#include "core/TrajectoryPlanner.h"

class SimulationEngine : public QObject, public IMotionEngine {
    Q_OBJECT
    Q_INTERFACES(IMotionEngine)

public:
    SimulationEngine(QObject* parent = nullptr);
    ~SimulationEngine() override;

    bool initialize(const QVariantMap& config) override;
    void release() override;

    short moveAbs(int axis, double pos, double vel) override;
    short moveRel(int axis, double dist, double vel) override;
    short moveJog(int axis, int dir, double vel) override;
    short stop(int axis) override;
    short home(int axis) override;

    AxisState getAxisState(int axis) override;
    bool isInitialized() const override { return m_initialized; }
    bool isBusReady() const override { return m_busReady; }

    short setServo(int axis, bool on) override;
    short clearAlarm(int axis) override;
    short setHomingParams(int axis, const QVariantMap& params) override;

    short setPulseEquiv(int axis, double equiv) override;
    double getPulseEquiv(int axis) override;

    short lineInterpolation(int coord, const QList<int>& axes,
                            const QList<double>& targets, double vel) override;
    short arcInterpolation(int coord, const QList<int>& axes,
                           const QList<double>& targets,
                           double radius, int dir, double vel) override;
    short stopInterpolation(int coord) override;
    bool isInterpolationDone(int coord) override;

    void setDefaultAccel(double a) { m_defaultAccel = a; }
    void setDefaultJerk(double j) { m_defaultJerk = j; }
    double defaultAccel() const { return m_defaultAccel; }
    double defaultJerk() const { return m_defaultJerk; }

    const TrajectoryResult& lastTrajectory(int axis) const;

signals:
    void stateUpdated(int axis);
    void trajectoryGenerated(int axis, const TrajectoryResult& result);

private:
    struct SimAxisState {
        double position = 0.0;
        double velocity = 0.0;
        double acceleration = 0.0;
        double jerk = 0.0;
        bool isMoving = false;
        bool isServoOn = true;
        bool isAlarm = false;
        int errorCode = 0;
        double pulseEquiv = 1.0;
        bool jogActive = false;
        int jogDir = 0;
        double jogVel = 0;
        TrajectoryResult lastTraj;
    };

    short simulateMotion(int axis, double startPos, double endPos,
                         double vel, double accel, double jerk);
    void playbackTrajectory(int axis, const TrajectoryResult& result);
    QMap<int, SimAxisState>& axes() { return m_axes; }
    QMap<int, SimAxisState> m_axes;

    bool m_initialized = false;
    bool m_busReady = false;
    double m_defaultAccel = 200.0;
    double m_defaultJerk = 500.0;
    std::atomic<int> m_interpolationCoord{-1};
    QMap<int, bool> m_interpolationDone;
};

#endif