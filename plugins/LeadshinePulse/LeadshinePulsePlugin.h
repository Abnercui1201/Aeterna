#ifndef LEADSHINEPULSEPLUGIN_H
#define LEADSHINEPULSEPLUGIN_H

#include <QObject>
#include <QtPlugin>
#include "IMotionEngine.h"
#include <windows.h>
#ifndef _int64
#define _int64 long long
#endif
#include "LTDMC.h"

class LeadshinePulsePlugin : public QObject, public IMotionEngine {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IMotionEngine_IID)
    Q_INTERFACES(IMotionEngine)

public:
    LeadshinePulsePlugin(QObject* parent = nullptr);
    virtual ~LeadshinePulsePlugin();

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
    bool isBusReady() const override { return true; } // Pulse cards are always "ready"

    short setServo(int axis, bool on) override;
    short clearAlarm(int axis) override;
    short setHomingParams(int axis, const QVariantMap& params) override;

private:
    bool m_initialized;
    uint16_t m_cardNo;
};

#endif // LEADSHINEPULSEPLUGIN_H
