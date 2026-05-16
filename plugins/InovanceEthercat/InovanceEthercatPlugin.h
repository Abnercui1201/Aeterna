#ifndef INOVANCEETHERCATPLUGIN_H
#define INOVANCEETHERCATPLUGIN_H

#include <QObject>
#include <QVariantMap>
#include <QList>
#include <cstring>
#include "../../shared/IMotionEngine.h"
#include "IMC_Library.h"
#include "errorcode.h"

class InovanceEthercatPlugin : public QObject, public IMotionEngine
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IMotionEngine_IID)
    Q_INTERFACES(IMotionEngine)

public:
    explicit InovanceEthercatPlugin(QObject *parent = nullptr);
    ~InovanceEthercatPlugin() override;

    bool initialize(const QVariantMap& config) override;
    void release() override;

    short moveAbs(int axis, double pos, double vel) override;
    short moveRel(int axis, double dist, double vel) override;
    short moveJog(int axis, int dir, double vel) override;
    short stop(int axis) override;
    short home(int axis) override;

    AxisState getAxisState(int axis) override;
    bool isInitialized() const override;
    bool isBusReady() const override;

    short setServo(int axis, bool on) override;
    short clearAlarm(int axis) override;
    short setHomingParams(int axis, const QVariantMap& params) override;

    short setPulseEquiv(int axis, double equiv) override;
    double getPulseEquiv(int axis) override;

    short lineInterpolation(int coord, const QList<int>& axes,
                            const QList<double>& targets, double vel) override;
    short arcInterpolation(int coord, const QList<int>& axes,
                           const QList<double>& targets, double radius,
                           int dir, double vel) override;
    short stopInterpolation(int coord) override;
    bool isInterpolationDone(int coord) override;

private:
    short m_cardNo = 0;
    short m_numAxes = 4;
    bool m_initialized = false;
    bool m_busReady = false;

    double m_defaultAcc = 200.0;
    double m_defaultDec = 200.0;
    double m_defaultJerk = 500.0;

    bool m_servoOn[64];
    double m_pulseEquiv[64];
    THomingPara m_homingParams[64];

    void ensureMotionParams(int axis, double vel = 0.0);
};

#endif // INOVANCEETHERCATPLUGIN_H