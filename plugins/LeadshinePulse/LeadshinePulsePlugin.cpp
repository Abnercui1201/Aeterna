#include "LeadshinePulsePlugin.h"
#include <QDebug>
#include <QDateTime>

LeadshinePulsePlugin::LeadshinePulsePlugin(QObject* parent)
    : QObject(parent), m_initialized(false), m_cardNo(0) {
}

LeadshinePulsePlugin::~LeadshinePulsePlugin() {
    release();
}

bool LeadshinePulsePlugin::initialize(const QVariantMap& config) {
    if (m_initialized) return true;

    m_cardNo = config.value("cardNo", 0).toInt();
    
    // Board initialization (Pulse cards also use dmc_board_init in many Leadshine SDKs)
    short res = dmc_board_init();
    if (res <= 0) {
        qWarning() << "Leadshine Pulse Board Init Failed:" << res;
        return false;
    }

    m_initialized = true;
    qInfo() << "Leadshine Pulse Plugin Initialized. CardNo:" << m_cardNo;
    return true;
}

void LeadshinePulsePlugin::release() {
    if (m_initialized) {
        dmc_board_close();
        m_initialized = false;
        qInfo() << "Leadshine Pulse Plugin Released.";
    }
}

short LeadshinePulsePlugin::moveAbs(int axis, double pos, double vel) {
    if (!m_initialized) return -1;
    // Pulse-specific logic if different, but often the same function
    return dmc_pmove(m_cardNo, static_cast<uint16_t>(axis), static_cast<int32_t>(pos), 0);
}

short LeadshinePulsePlugin::moveRel(int axis, double dist, double vel) {
    if (!m_initialized) return -1;
    return dmc_pmove(m_cardNo, static_cast<uint16_t>(axis), static_cast<int32_t>(dist), 1);
}

short LeadshinePulsePlugin::moveJog(int axis, int dir, double vel) {
    if (!m_initialized) return -1;
    return -1; // Placeholder
}

short LeadshinePulsePlugin::stop(int axis) {
    if (!m_initialized) return -1;
    return dmc_stop(m_cardNo, static_cast<uint16_t>(axis), 0);
}

short LeadshinePulsePlugin::home(int axis) {
    if (!m_initialized) return -1;
    return dmc_home_move(m_cardNo, static_cast<uint16_t>(axis));
}

AxisState LeadshinePulsePlugin::getAxisState(int axis) {
    AxisState state;
    state.axisId = axis;
    if (!m_initialized) return state;

    double pos = 0;
    dmc_get_position_unit(m_cardNo, static_cast<uint16_t>(axis), &pos);
    state.position = pos;
    state.timestamp = QDateTime::currentMSecsSinceEpoch();
    
    return state;
}

short LeadshinePulsePlugin::setServo(int axis, bool on) {
    if (!m_initialized) return -1;
    return dmc_write_sevon_pin(m_cardNo, static_cast<uint16_t>(axis), on ? 0 : 1);
}

short LeadshinePulsePlugin::clearAlarm(int axis) {
    if (!m_initialized) return -1;
    return dmc_write_erc_pin(m_cardNo, static_cast<uint16_t>(axis), 0);
}

short LeadshinePulsePlugin::setHomingParams(int axis, const QVariantMap& params) {
    if (!m_initialized) return -1;
    return 0;
}
