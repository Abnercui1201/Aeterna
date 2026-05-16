#ifndef SIMULATIONENGINEPLUGIN_H
#define SIMULATIONENGINEPLUGIN_H

#include <QObject>
#include <QtPlugin>
#include <QElapsedTimer>
#include <QMap>
#include "IMotionEngine.h"

class SimulationEnginePlugin : public QObject, public IMotionEngine {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IMotionEngine_IID)
    Q_INTERFACES(IMotionEngine)

public:
    SimulationEnginePlugin(QObject* parent = nullptr);
    virtual ~SimulationEnginePlugin();

    // IMotionEngine implementation
    bool initialize(const QVariantMap& config) override;
    void release() override;

    short moveAbs(int axis, double pos, double vel) override;
    short moveRel(int axis, double dist, double vel) override;
    short moveJog(int axis, int dir, double vel) override;
    short stop(int axis) override;
    short home(int axis) override;

    AxisState getAxisState(int axis) override;
    bool isInitialized() const override { return m_initialized; }
    bool isBusReady() const override { return true; }

    short setServo(int axis, bool on) override;
    short clearAlarm(int axis) override;
    short setHomingParams(int axis, const QVariantMap& params) override;

    short setPulseEquiv(int axis, double equiv) override;
    double getPulseEquiv(int axis) override;

    short lineInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double vel) override;
    short arcInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double radius, int dir, double vel) override;
    short stopInterpolation(int coord) override;
    bool isInterpolationDone(int coord) override;

private:
    bool m_initialized;
    struct SimAxis {
        double currentPos;
        double targetPos;
        double velocity;
        double pulseEquiv;
        bool isMoving;
        bool servoOn;
        QElapsedTimer lastUpdate;
    };
    QMap<int, SimAxis> m_axes;
};

#endif // SIMULATIONENGINEPLUGIN_H
