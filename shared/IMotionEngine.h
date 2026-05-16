#ifndef IMOTIONENGINE_H
#define IMOTIONENGINE_H

#include <QtCore/qglobal.h>
#include <QtCore/QVariantMap>
#include <QtCore/QString>
#include <QtCore/QList>
#include <QtCore/QtPlugin>
#include <cstdint>

/**
 * @brief Axis state structure for real-time diagnostics
 */
struct AxisState {
    int axisId;
    double position;
    double velocity;
    double followingError;
    uint32_t statusWord;
    bool isServoOn;
    bool isAlarm;
    bool isHomed;
    bool isMoving;
    qint64 timestamp;

    AxisState() : axisId(0), position(0), velocity(0), followingError(0), 
                  statusWord(0), isServoOn(false), isAlarm(false), isHomed(false), isMoving(false), timestamp(0) {}
};

/**
 * @brief Core interface for motion control engines (EtherCAT, Pulse, Googol, etc.)
 * Designed as a Qt Plugin interface for hot-swap support.
 */
class IMotionEngine {
public:
    virtual ~IMotionEngine() {}

    // Initializations
    virtual bool initialize(const QVariantMap& config) = 0;
    virtual void release() = 0;

    // Movement Commands
    virtual short moveAbs(int axis, double pos, double vel) = 0;
    virtual short moveRel(int axis, double dist, double vel) = 0;
    virtual short moveJog(int axis, int dir, double vel) = 0;
    virtual short stop(int axis) = 0;
    virtual short home(int axis) = 0;

    // Status Queries
    virtual AxisState getAxisState(int axis) = 0;
    virtual bool isInitialized() const = 0;
    virtual bool isBusReady() const = 0;

    // Direct IO / Special
    virtual short setServo(int axis, bool on) = 0;
    virtual short clearAlarm(int axis) = 0;
    virtual short setHomingParams(int axis, const QVariantMap& params) = 0;

    // Pulse Equivalent (pulse/unit ratio)
    virtual short setPulseEquiv(int axis, double equiv) = 0;
    virtual double getPulseEquiv(int axis) = 0;

    // Multi-axis interpolation
    virtual short lineInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double vel) = 0;
    virtual short arcInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double radius, int dir, double vel) = 0;
    virtual short stopInterpolation(int coord) = 0;
    virtual bool isInterpolationDone(int coord) = 0;
};

// Define the identifier for the interface
#define IMotionEngine_IID "com.aeterna.IMotionEngine/1.0"
Q_DECLARE_INTERFACE(IMotionEngine, IMotionEngine_IID)

#endif // IMOTIONENGINE_H
