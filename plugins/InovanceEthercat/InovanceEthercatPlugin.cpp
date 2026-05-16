#include "InovanceEthercatPlugin.h"
#include <QDebug>
#include <QDateTime>

InovanceEthercatPlugin::InovanceEthercatPlugin(QObject *parent)
    : QObject(parent)
{
    for (short i = 0; i < 64; ++i) {
        m_pulseEquiv[i] = 1.0;
        m_servoOn[i] = false;
        memset(&m_homingParams[i], 0, sizeof(THomingPara));
    }
}

InovanceEthercatPlugin::~InovanceEthercatPlugin()
{
    release();
}

bool InovanceEthercatPlugin::initialize(const QVariantMap& config)
{
    if (m_initialized) return true;

    m_cardNo = static_cast<short>(config.value("cardNo", 0).toInt());
    m_numAxes = static_cast<short>(config.value("numAxes", 4).toInt());
    if (m_numAxes < 1) m_numAxes = 1;
    if (m_numAxes > 64) m_numAxes = 64;

    m_defaultAcc  = config.value("defaultAcc", 200.0).toDouble();
    m_defaultDec  = config.value("defaultDec", 200.0).toDouble();
    m_defaultJerk = config.value("defaultJerk", 500.0).toDouble();

    short cardCount = 0;
    short cardList[4] = {0};
    int ret = IMC_GetCardsNum(&cardCount, cardList);
    if (ret != EXE_SUCCESS) {
        qWarning() << "[Inovance] IMC_GetCardsNum failed, err =" << Qt::hex << ret;
        return false;
    }
    qInfo() << "[Inovance] Found" << cardCount << "card(s)";

    bool cardFound = false;
    for (short i = 0; i < cardCount; ++i) {
        if (cardList[i] == m_cardNo) {
            cardFound = true;
            break;
        }
    }
    if (!cardFound) {
        qWarning() << "[Inovance] Card" << m_cardNo << "not found";
        return false;
    }

    ret = IMC_OpenCard(m_cardNo);
    if (ret != EXE_SUCCESS) {
        qWarning() << "[Inovance] IMC_OpenCard failed, err =" << Qt::hex << ret;
        return false;
    }
    qInfo() << "[Inovance] Card" << m_cardNo << "opened";

    ret = IMC_ScanCardEcat(m_cardNo, 40);
    if (ret != EXE_SUCCESS) {
        qWarning() << "[Inovance] IMC_ScanCardEcat failed, err =" << Qt::hex << ret;
        IMC_CloseCard(m_cardNo);
        return false;
    }
    m_busReady = true;
    qInfo() << "[Inovance] EtherCAT scan complete, bus ready";

    TMtPara mtPara;
    mtPara.bgVel    = 0;
    mtPara.maxVel   = 1000.0;
    mtPara.maxAcc   = m_defaultAcc;
    mtPara.maxDec   = m_defaultDec;
    mtPara.maxJerk  = m_defaultJerk;
    mtPara.stopDec  = m_defaultDec;
    mtPara.eStopDec = m_defaultDec * 2.0;

    for (short i = 0; i < m_numAxes; ++i) {
        ret = IMC_SetAxMaxMtPara(m_cardNo, i, &mtPara);
        if (ret != EXE_SUCCESS)
            qWarning() << "[Inovance] IMC_SetAxMaxMtPara axis" << i << "err =" << Qt::hex << ret;
    }

    m_initialized = true;
    qInfo() << "[Inovance] InovanceEthercatPlugin initialized, cardNo =" << m_cardNo
             << ", numAxes =" << m_numAxes;
    return true;
}

void InovanceEthercatPlugin::release()
{
    if (!m_initialized) return;

    for (short i = 0; i < m_numAxes; ++i) {
        if (m_servoOn[i]) {
            IMC_ServoOff(m_cardNo, i);
            m_servoOn[i] = false;
        }
    }

    IMC_CloseCard(m_cardNo);
    m_initialized = false;
    m_busReady = false;
    qInfo() << "[Inovance] InovanceEthercatPlugin released";
}

void InovanceEthercatPlugin::ensureMotionParams(int axis, double vel)
{
    TMtPara para;
    para.bgVel   = 0;
    para.maxVel  = (vel > 0) ? vel : 1000.0;
    para.maxAcc  = m_defaultAcc;
    para.maxDec  = m_defaultDec;
    para.maxJerk = m_defaultJerk;
    para.stopDec = m_defaultDec;
    para.eStopDec = m_defaultDec * 2.0;
    IMC_SetAxMaxMtPara(m_cardNo, static_cast<short>(axis), &para);
}

short InovanceEthercatPlugin::moveAbs(int axis, double pos, double vel)
{
    if (!m_initialized || !m_busReady) return ERR_AX_SVOFF;

    ensureMotionParams(axis, vel);
    return static_cast<short>(IMC_StartPtpMove(m_cardNo,
        static_cast<short>(axis), pos, 0));
}

short InovanceEthercatPlugin::moveRel(int axis, double dist, double vel)
{
    if (!m_initialized || !m_busReady) return ERR_AX_SVOFF;

    ensureMotionParams(axis, vel);
    return static_cast<short>(IMC_StartPtpMove(m_cardNo,
        static_cast<short>(axis), dist, 1));
}

short InovanceEthercatPlugin::moveJog(int axis, int dir, double vel)
{
    if (!m_initialized || !m_busReady) return ERR_AX_SVOFF;

    double tgVel = (dir > 0) ? vel : -vel;
    return static_cast<short>(IMC_StartJogMove(m_cardNo,
        static_cast<short>(axis), tgVel));
}

short InovanceEthercatPlugin::stop(int axis)
{
    if (!m_initialized) return ERR_CARD_OPEN;

    return static_cast<short>(IMC_StopMove(m_cardNo,
        static_cast<short>(axis), 1));
}

short InovanceEthercatPlugin::home(int axis)
{
    if (!m_initialized || !m_busReady) return ERR_AX_SVOFF;

    return static_cast<short>(IMC_StartHoming(m_cardNo,
        static_cast<short>(axis), &m_homingParams[axis]));
}

AxisState InovanceEthercatPlugin::getAxisState(int axis)
{
    AxisState state;
    state.axisId = axis;
    state.isServoOn = false;
    state.isAlarm = false;
    state.isHomed = false;
    state.isMoving = false;

    if (!m_initialized) return state;

    short ax = static_cast<short>(axis);

    double pos = 0.0;
    IMC_GetAxPrfPos(m_cardNo, ax, &pos);
    state.position = pos;

    double vel = 0.0;
    IMC_GetAxPrfVel(m_cardNo, ax, &vel);
    state.velocity = vel;

    int sts = 0;
    IMC_GetAxSts(m_cardNo, ax, &sts);

    state.isServoOn = (sts & AX_SVON_BIT) != 0;
    state.isAlarm   = (sts & AX_ALARM_BIT) != 0;
    state.isMoving  = (sts & AX_BUSY_BIT) != 0;
    state.isHomed   = (sts & AX_HM_BIT) != 0;
    state.statusWord = static_cast<uint32_t>(sts);

    state.followingError = 0.0;
    state.timestamp = QDateTime::currentDateTime().toMSecsSinceEpoch();

    return state;
}

bool InovanceEthercatPlugin::isInitialized() const
{
    return m_initialized;
}

bool InovanceEthercatPlugin::isBusReady() const
{
    return m_busReady;
}

short InovanceEthercatPlugin::setServo(int axis, bool on)
{
    if (!m_initialized) return ERR_CARD_OPEN;

    short ax = static_cast<short>(axis);
    int ret;
    if (on) {
        ret = IMC_ServoOn(m_cardNo, ax);
        if (ret == EXE_SUCCESS) m_servoOn[ax] = true;
    } else {
        ret = IMC_ServoOff(m_cardNo, ax);
        if (ret == EXE_SUCCESS) m_servoOn[ax] = false;
    }
    return static_cast<short>(ret);
}

short InovanceEthercatPlugin::clearAlarm(int axis)
{
    if (!m_initialized) return ERR_CARD_OPEN;

    return static_cast<short>(IMC_ClrAxSts(m_cardNo,
        static_cast<short>(axis)));
}

short InovanceEthercatPlugin::setHomingParams(int axis, const QVariantMap& params)
{
    short ax = static_cast<short>(axis);

    m_homingParams[ax].homeMethod = static_cast<short>(
        params.value("homeMethod", 1).toInt());
    m_homingParams[ax].highVel = static_cast<unsigned int>(
        params.value("highVel", 10000).toUInt());
    m_homingParams[ax].lowVel = static_cast<unsigned int>(
        params.value("lowVel", 1000).toUInt());
    m_homingParams[ax].acc = static_cast<unsigned int>(
        params.value("acc", 5000).toUInt());
    m_homingParams[ax].offset = static_cast<int>(
        params.value("offset", 0).toInt());

    return static_cast<short>(EXE_SUCCESS);
}

short InovanceEthercatPlugin::setPulseEquiv(int axis, double equiv)
{
    short ax = static_cast<short>(axis);
    m_pulseEquiv[ax] = equiv;

    return static_cast<short>(IMC_SyncAxPos(m_cardNo, ax));
}

double InovanceEthercatPlugin::getPulseEquiv(int axis)
{
    return m_pulseEquiv[static_cast<short>(axis)];
}

short InovanceEthercatPlugin::lineInterpolation(int coord,
    const QList<int>& axes, const QList<double>& targets, double vel)
{
    Q_UNUSED(coord)
    Q_UNUSED(axes)
    Q_UNUSED(targets)
    Q_UNUSED(vel)
    qWarning() << "[Inovance] lineInterpolation not yet implemented";
    return -1;
}

short InovanceEthercatPlugin::arcInterpolation(int coord,
    const QList<int>& axes, const QList<double>& targets,
    double radius, int dir, double vel)
{
    Q_UNUSED(coord)
    Q_UNUSED(axes)
    Q_UNUSED(targets)
    Q_UNUSED(radius)
    Q_UNUSED(dir)
    Q_UNUSED(vel)
    qWarning() << "[Inovance] arcInterpolation not yet implemented";
    return -1;
}

short InovanceEthercatPlugin::stopInterpolation(int coord)
{
    Q_UNUSED(coord)
    return -1;
}

bool InovanceEthercatPlugin::isInterpolationDone(int coord)
{
    Q_UNUSED(coord)
    return true;
}