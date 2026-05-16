#ifndef MOTIONCONTROLLER_H
#define MOTIONCONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QString>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// Fix MinGW compatibility for Leadshine SDK
#ifdef __GNUC__
#ifndef _int64
#define _int64 long long
#endif
#endif

#include "LTDMC.h"

class MotionController : public QObject
{
    Q_OBJECT
public:
    explicit MotionController(QObject *parent = nullptr);
    ~MotionController();

    bool init();
    void close();
    void setAxis(int axis);

    // Commands
    void setEnable(bool on);
    void clearAlarm();
    void stop();
    void jog(int dir, double vel);
    void moveAbs(double pos, double vel, double acc, double dec);
    void moveRel(double dist, double vel, double acc, double dec);
    void home(double lowVel, double highVel, double acc, double dec, int mode, int dir);

signals:
    void statusUpdated(double pos, double vel, bool isMoving, int stateMachine, int errCode);
    void alarmReported(const QString &msg);

private slots:
    void onPollTimer();

private:
    WORD m_cardId = 0;
    WORD m_axis = 0;
    QTimer *m_pollTimer;
    bool m_initialized = false;
};

#endif // MOTIONCONTROLLER_H
