#include "LeadshineEthercatPlugin.h"
#include <QDebug>
#include <QDateTime>
#include <vector>

LeadshineEthercatPlugin::LeadshineEthercatPlugin(QObject* parent)
    : QObject(parent), m_initialized(false), m_busReady(false), m_cardNo(0) {
}

LeadshineEthercatPlugin::~LeadshineEthercatPlugin() {
    release();
}

bool LeadshineEthercatPlugin::initialize(const QVariantMap& config) {
    if (m_initialized) return true;

    m_cardNo = config.value("cardNo", 0).toInt();
    
    // Board initialization
    short res = dmc_board_init();
    if (res <= 0) {
        qWarning() << "Leadshine Board Init Failed:" << res;
        return false;
    }

    m_initialized = true;
    
    // Check Bus Status
    uint32_t busStatus = 0;
    // dmc_get_bus_state(m_cardNo, &busStatus); 
    // Note: In a real implementation, we would wait for bus ready.
    m_busReady = true; 
    
    qInfo() << "Leadshine EtherCAT Plugin Initialized. CardNo:" << m_cardNo;
    return true;
}

void LeadshineEthercatPlugin::release() {
    if (m_initialized) {
        dmc_board_close();
        m_initialized = false;
        m_busReady = false;
        qInfo() << "Leadshine EtherCAT Plugin Released.";
    }
}

short LeadshineEthercatPlugin::moveAbs(int axis, double pos, double vel) {
    if (!m_initialized) return -1;
    double defaultVel = (vel > 0) ? vel : 3000.0;
    dmc_set_profile(m_cardNo, static_cast<uint16_t>(axis), 0, defaultVel, 0.1, 0.1, 0);
    dmc_set_s_profile(m_cardNo, static_cast<uint16_t>(axis), 0, 0);
    return dmc_pmove(m_cardNo, static_cast<uint16_t>(axis), pos, 1);
}

short LeadshineEthercatPlugin::moveRel(int axis, double dist, double vel) {
    if (!m_initialized) return -1;
    double defaultVel = (vel > 0) ? vel : 3000.0;
    dmc_set_profile(m_cardNo, static_cast<uint16_t>(axis), 0, defaultVel, 0.1, 0.1, 0);
    dmc_set_s_profile(m_cardNo, static_cast<uint16_t>(axis), 0, 0);
    return dmc_pmove(m_cardNo, static_cast<uint16_t>(axis), dist, 0);
}

short LeadshineEthercatPlugin::moveJog(int axis, int dir, double vel) {
    if (!m_initialized) return -1;
    double defaultVel = (vel > 0) ? vel : 1000.0;
    dmc_set_profile(m_cardNo, static_cast<uint16_t>(axis), 0, defaultVel, 0.1, 0.1, 0);
    dmc_set_s_profile(m_cardNo, static_cast<uint16_t>(axis), 0, 0);
    return dmc_vmove(m_cardNo, static_cast<uint16_t>(axis), static_cast<uint16_t>(dir));
}

short LeadshineEthercatPlugin::stop(int axis) {
    if (!m_initialized) return -1;
    return dmc_stop(m_cardNo, static_cast<uint16_t>(axis), 0);
}

short LeadshineEthercatPlugin::home(int axis) {
    if (!m_initialized) return -1;
    return dmc_home_move(m_cardNo, static_cast<uint16_t>(axis));
}

AxisState LeadshineEthercatPlugin::getAxisState(int axis) {
    AxisState state;
    state.axisId = axis;
    if (!m_initialized) return state;

    long pos = dmc_get_position(m_cardNo, static_cast<uint16_t>(axis));
    double vel = dmc_read_current_speed(m_cardNo, static_cast<uint16_t>(axis));
    
    state.position = static_cast<double>(pos);
    state.velocity = vel;
    state.isMoving = (dmc_check_done(m_cardNo, static_cast<uint16_t>(axis)) == 0);
    state.timestamp = QDateTime::currentMSecsSinceEpoch();
    
    return state;
}

short LeadshineEthercatPlugin::setServo(int axis, bool on) {
    if (!m_initialized) return -1;
    if (on) {
        return nmc_set_axis_enable(m_cardNo, static_cast<uint16_t>(axis));
    } else {
        return nmc_set_axis_disable(m_cardNo, static_cast<uint16_t>(axis));
    }
}

short LeadshineEthercatPlugin::clearAlarm(int axis) {
    if (!m_initialized) return -1;
    return dmc_write_erc_pin(m_cardNo, static_cast<uint16_t>(axis), 0);
}

short LeadshineEthercatPlugin::setHomingParams(int axis, const QVariantMap& params) {
    if (!m_initialized) return -1;
    return 0;
}

short LeadshineEthercatPlugin::setPulseEquiv(int axis, double equiv) {
    if (!m_initialized) return -1;
    return dmc_set_equiv(m_cardNo, static_cast<uint16_t>(axis), equiv);
}

double LeadshineEthercatPlugin::getPulseEquiv(int axis) {
    if (!m_initialized) return 0.0;
    double equiv = 0.0;
    dmc_get_equiv(m_cardNo, static_cast<uint16_t>(axis), &equiv);
    return equiv;
}

short LeadshineEthercatPlugin::lineInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double vel) {
    if (!m_initialized || axes.isEmpty() || targets.isEmpty()) return -1;
    
    int axisNum = axes.size();
    std::vector<uint16_t> axisList(axisNum);
    std::vector<double> distList(axisNum);
    
    for (int i = 0; i < axisNum; ++i) {
        axisList[i] = static_cast<uint16_t>(axes[i]);
        distList[i] = targets[i];
    }
    
    dmc_set_vector_profile_unit(m_cardNo, static_cast<uint16_t>(coord), 0, vel, 0.1, 0.1, 0);
    return dmc_line_unit(m_cardNo, static_cast<uint16_t>(coord), static_cast<uint16_t>(axisNum), axisList.data(), distList.data(), 0);
}

short LeadshineEthercatPlugin::arcInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double radius, int dir, double vel) {
    if (!m_initialized || axes.size() < 2 || targets.size() < 2) return -1;
    
    int axisNum = axes.size();
    std::vector<uint16_t> axisList(axisNum);
    std::vector<double> targetPos(axisNum);
    
    for (int i = 0; i < axisNum; ++i) {
        axisList[i] = static_cast<uint16_t>(axes[i]);
        targetPos[i] = targets[i];
    }
    
    dmc_set_vector_profile_unit(m_cardNo, static_cast<uint16_t>(coord), 0, vel, 0.1, 0.1, 0);
    return dmc_arc_move_radius_unit(m_cardNo, static_cast<uint16_t>(coord), static_cast<uint16_t>(axisNum), axisList.data(), targetPos.data(), radius, static_cast<uint16_t>(dir), 0, 0);
}

short LeadshineEthercatPlugin::stopInterpolation(int coord) {
    if (!m_initialized) return -1;
    return dmc_stop(m_cardNo, static_cast<uint16_t>(coord), 0);
}

bool LeadshineEthercatPlugin::isInterpolationDone(int coord) {
    if (!m_initialized) return true;
    return (dmc_check_done(m_cardNo, static_cast<uint16_t>(coord)) == 1);
}
