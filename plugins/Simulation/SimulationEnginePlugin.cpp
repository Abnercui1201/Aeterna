#include "SimulationEnginePlugin.h"
#include <QDateTime>
#include <cmath>
#include <QDebug>

SimulationEnginePlugin::SimulationEnginePlugin(QObject* parent)
    : QObject(parent), m_initialized(false) {
}

SimulationEnginePlugin::~SimulationEnginePlugin() {
    release();
}

bool SimulationEnginePlugin::initialize(const QVariantMap& config) {
    m_initialized = true;
    for (int i = 0; i < 8; ++i) {
        SimAxis axis;
        axis.currentPos = 0;
        axis.targetPos = 0;
        axis.velocity = 0;
        axis.pulseEquiv = 1.0;
        axis.isMoving = false;
        axis.servoOn = false;
        axis.lastUpdate.start();
        m_axes[i] = axis;
    }
    qInfo() << "Simulation Motion Engine Initialized.";
    return true;
}

void SimulationEnginePlugin::release() {
    m_initialized = false;
}

short SimulationEnginePlugin::moveAbs(int axis, double pos, double vel) {
    if (!m_axes.contains(axis)) return -1;
    m_axes[axis].targetPos = pos;
    m_axes[axis].velocity = std::abs(vel);
    m_axes[axis].isMoving = true;
    m_axes[axis].lastUpdate.restart();
    return 0;
}

short SimulationEnginePlugin::moveRel(int axis, double dist, double vel) {
    if (!m_axes.contains(axis)) return -1;
    return moveAbs(axis, m_axes[axis].currentPos + dist, vel);
}

short SimulationEnginePlugin::moveJog(int axis, int dir, double vel) {
    return moveAbs(axis, dir > 0 ? 9999999 : -9999999, vel);
}

short SimulationEnginePlugin::stop(int axis) {
    if (!m_axes.contains(axis)) return -1;
    m_axes[axis].isMoving = false;
    m_axes[axis].targetPos = m_axes[axis].currentPos;
    return 0;
}

short SimulationEnginePlugin::home(int axis) {
    return moveAbs(axis, 0, 100);
}

AxisState SimulationEnginePlugin::getAxisState(int axis) {
    AxisState state;
    state.axisId = axis;
    state.timestamp = QDateTime::currentMSecsSinceEpoch();

    if (!m_axes.contains(axis)) return state;

    SimAxis& a = m_axes[axis];
    if (a.isMoving && a.velocity > 0) {
        double elapsedSec = a.lastUpdate.restart() / 1000.0;
        double diff = a.targetPos - a.currentPos;
        double moveStep = a.velocity * elapsedSec;

        if (std::abs(diff) <= moveStep) {
            a.currentPos = a.targetPos;
            a.isMoving = false;
        } else {
            a.currentPos += (diff > 0 ? 1.0 : -1.0) * moveStep;
        }
    }

    state.position = a.currentPos;
    state.velocity = a.isMoving ? a.velocity : 0;
    state.isMoving = a.isMoving;
    state.isServoOn = a.servoOn;
    state.isAlarm = false;

    return state;
}

short SimulationEnginePlugin::setServo(int axis, bool on) {
    if (!m_axes.contains(axis)) return -1;
    m_axes[axis].servoOn = on;
    return 0;
}

short SimulationEnginePlugin::clearAlarm(int axis) {
    return 0;
}

short SimulationEnginePlugin::setHomingParams(int axis, const QVariantMap& params) {
    return 0;
}

short SimulationEnginePlugin::setPulseEquiv(int axis, double equiv) {
    if (!m_axes.contains(axis)) return -1;
    m_axes[axis].pulseEquiv = equiv;
    return 0;
}

double SimulationEnginePlugin::getPulseEquiv(int axis) {
    if (!m_axes.contains(axis)) return 0.0;
    return m_axes[axis].pulseEquiv;
}

short SimulationEnginePlugin::lineInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double vel) {
    if (!m_initialized) return -1;
    for (int i = 0; i < axes.size(); ++i) {
        if (m_axes.contains(axes[i])) {
            m_axes[axes[i]].targetPos = targets[i];
            m_axes[axes[i]].velocity = vel;
            m_axes[axes[i]].isMoving = true;
            m_axes[axes[i]].lastUpdate.restart();
        }
    }
    return 0;
}

short SimulationEnginePlugin::arcInterpolation(int coord, const QList<int>& axes, const QList<double>& targets, double radius, int dir, double vel) {
    return lineInterpolation(coord, axes, targets, vel);
}

short SimulationEnginePlugin::stopInterpolation(int coord) {
    for (auto it = m_axes.begin(); it != m_axes.end(); ++it) {
        it.value().isMoving = false;
        it.value().targetPos = it.value().currentPos;
    }
    return 0;
}

bool SimulationEnginePlugin::isInterpolationDone(int coord) {
    for (auto it = m_axes.begin(); it != m_axes.end(); ++it) {
        if (it.value().isMoving) return false;
    }
    return true;
}
