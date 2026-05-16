#include "motioncontroller.h"
#include <QDebug>
#include "LogHandler.h"

MotionController::MotionController(QObject *parent)
    : QObject(parent), m_initialized(false), m_cardId(0), m_axis(0)
{
    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout, this, &MotionController::onPollTimer);
}

MotionController::~MotionController()
{
    close();
}

bool MotionController::init()
{
    LogHandler::getInstance()->info("Initializing Leadshine Motion Controller...");
    if (dmc_board_init() <= 0) {
        LogHandler::getInstance()->error("Failed to initialize board!");
        emit alarmReported("Failed to initialize board!");
        return false;
    }

    WORD wCardNum;
    WORD arrwCardList[8];
    DWORD arrdwCardTypeList[8];
    dmc_get_CardInfList(&wCardNum, arrdwCardTypeList, arrwCardList);
    
    if (wCardNum > 0) {
        m_cardId = arrwCardList[0];
        m_initialized = true;
        m_pollTimer->start(50);
        return true;
    } else {
        emit alarmReported("No cards found!");
        return false;
    }
}

void MotionController::close()
{
    if (m_initialized) {
        m_pollTimer->stop();
        // nmc_set_axis_disable(m_cardId, m_axis); // Removed as per Zero-Downtime Philosophy
        dmc_board_close();
        m_initialized = false;
    }
}

void MotionController::setAxis(int axis)
{
    m_axis = (WORD)axis;
}

void MotionController::setEnable(bool on)
{
    if (!m_initialized) return;
    if (on) {
        nmc_set_axis_enable(m_cardId, m_axis);
    } else {
        nmc_set_axis_disable(m_cardId, m_axis);
    }
}

void MotionController::clearAlarm()
{
    if (!m_initialized) return;
    // For EtherCAT cards, nmc_set_alarm_clear is typically used.
    // Port 0, Node 0 (Axis 0 maps to node 0 usually)
    nmc_set_alarm_clear(m_cardId, 2, 0); // Port 2 is often the EtherCAT port
}

void MotionController::stop()
{
    if (!m_initialized) return;
    dmc_stop(m_cardId, m_axis, 0); // 0 for sudden stop, 1 for deceleration stop
}

void MotionController::jog(int dir, double vel)
{
    if (!m_initialized) return;
    // dir: 1 for positive, 0 for negative
    dmc_set_profile_unit(m_cardId, m_axis, 0, vel, 0.1, 0.1, 0);
    dmc_vmove(m_cardId, m_axis, dir);
}

void MotionController::moveAbs(double pos, double vel, double acc, double dec)
{
    if (!m_initialized) return;
    dmc_set_profile_unit(m_cardId, m_axis, 0, vel, acc, dec, 0);
    dmc_pmove_unit(m_cardId, m_axis, pos, 1); // 1 for absolute
}

void MotionController::moveRel(double dist, double vel, double acc, double dec)
{
    if (!m_initialized) return;
    dmc_set_profile_unit(m_cardId, m_axis, 0, vel, acc, dec, 0);
    dmc_pmove_unit(m_cardId, m_axis, dist, 0); // 0 for relative
}

void MotionController::home(double lowVel, double highVel, double acc, double dec, int mode, int dir)
{
    if (!m_initialized) return;
    // Using simple home profile
    dmc_set_home_profile_unit(m_cardId, m_axis, lowVel, highVel, acc, dec);
    dmc_set_homemode(m_cardId, m_axis, dir, highVel, mode, 0);
    dmc_home_move(m_cardId, m_axis);
}

void MotionController::onPollTimer()
{
    if (!m_initialized) return;

    double pos = 0;
    double vel = 0;
    dmc_get_position_unit(m_cardId, m_axis, &pos);
    dmc_read_current_speed_unit(m_cardId, m_axis, &vel);

    bool isMoving = (dmc_check_done(m_cardId, m_axis) == 0);

    unsigned short stateMachine = 0;
    nmc_get_axis_state_machine(m_cardId, m_axis, &stateMachine);

    unsigned short errCode = 0;
    nmc_get_errcode(m_cardId, 2, &errCode);

    emit statusUpdated(pos, vel, isMoving, stateMachine, errCode);
}
