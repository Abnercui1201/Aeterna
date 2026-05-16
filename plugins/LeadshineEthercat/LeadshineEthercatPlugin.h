#ifndef LEADSHINEETHERCATPLUGIN_H
#define LEADSHINEETHERCATPLUGIN_H

#include <QObject>
#include <QtPlugin>
#include "IMotionEngine.h"
#include <windows.h>
#ifndef _int64
#define _int64 long long
#endif
#include "LTDMC.h"

class LeadshineEthercatPlugin : public QObject, public IMotionEngine {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IMotionEngine_IID)
    Q_INTERFACES(IMotionEngine)

public:
    LeadshineEthercatPlugin(QObject* parent = nullptr);
    virtual ~LeadshineEthercatPlugin();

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
    bool isBusReady() const override { return m_busReady; }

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
    bool m_busReady;
    uint16_t m_cardNo;
};

#endif // LEADSHINEETHERCATPLUGIN_H
