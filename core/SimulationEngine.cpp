#include "core/SimulationEngine.h"

SimulationEngine::SimulationEngine(QObject* parent)
    : QObject(parent) {
}

SimulationEngine::~SimulationEngine() {
    release();
}

bool SimulationEngine::initialize(const QVariantMap& config) {
    int numAxes = config.value("numAxes", 4).toInt();
    for (int i = 0; i < numAxes; i++) {
        SimAxisState state;
        state.position = 0.0;
        state.isServoOn = true;
        m_axes[i] = state;
    }
    m_busReady = true;
    m_initialized = true;
    return true;
}

void SimulationEngine::release() {
    m_initialized = false;
    m_busReady = false;
    m_axes.clear();
}

short SimulationEngine::moveAbs(int axis, double pos, double vel) {
    if (!m_initialized) return -1;
    if (!m_axes.contains(axis)) return -1;

    SimAxisState& st = m_axes[axis];
    double startPos = st.position;
    return simulateMotion(axis, startPos, pos, vel, m_defaultAccel, m_defaultJerk);
}

short SimulationEngine::moveRel(int axis, double dist, double vel) {
    if (!m_initialized) return -1;
    if (!m_axes.contains(axis)) return -1;

    SimAxisState& st = m_axes[axis];
    double startPos = st.position;
    double endPos = startPos + dist;
    return simulateMotion(axis, startPos, endPos, vel, m_defaultAccel, m_defaultJerk);
}

short SimulationEngine::moveJog(int axis, int dir, double vel) {
    if (!m_initialized) return -1;
    if (!m_axes.contains(axis)) return -1;

    SimAxisState& st = m_axes[axis];
    st.jogActive = true;
    st.jogDir = dir;
    st.jogVel = vel;
    st.isMoving = true;

    if (dir == 0) {
        st.velocity = vel;
    } else {
        st.velocity = -vel;
    }

    return 0;
}

short SimulationEngine::stop(int axis) {
    if (!m_axes.contains(axis)) return -1;
    SimAxisState& st = m_axes[axis];
    st.isMoving = false;
    st.jogActive = false;
    st.velocity = 0.0;
    st.acceleration = 0.0;
    st.jerk = 0.0;
    emit stateUpdated(axis);
    return 0;
}

short SimulationEngine::home(int axis) {
    if (!m_initialized) return -1;
    if (!m_axes.contains(axis)) return -1;
    return simulateMotion(axis, m_axes[axis].position, 0.0, 50.0, 100.0, 500.0);
}

AxisState SimulationEngine::getAxisState(int axis) {
    AxisState s;
    if (m_axes.contains(axis)) {
        SimAxisState& st = m_axes[axis];
        s.position = st.position;
        s.velocity = st.velocity;
        s.isMoving = st.isMoving;
        s.isServoOn = st.isServoOn;
        s.isAlarm = st.isAlarm;
    }
    return s;
}

short SimulationEngine::setServo(int axis, bool on) {
    if (!m_axes.contains(axis)) return -1;
    m_axes[axis].isServoOn = on;
    return 0;
}

short SimulationEngine::clearAlarm(int axis) {
    if (!m_axes.contains(axis)) return -1;
    m_axes[axis].isAlarm = false;
    m_axes[axis].errorCode = 0;
    return 0;
}

short SimulationEngine::setHomingParams(int axis, const QVariantMap& params) {
    (void)axis;
    (void)params;
    return 0;
}

short SimulationEngine::setPulseEquiv(int axis, double equiv) {
    if (!m_axes.contains(axis)) return -1;
    m_axes[axis].pulseEquiv = equiv;
    return 0;
}

double SimulationEngine::getPulseEquiv(int axis) {
    if (!m_axes.contains(axis)) return 1.0;
    return m_axes[axis].pulseEquiv;
}

short SimulationEngine::lineInterpolation(int coord, const QList<int>& axes,
                                          const QList<double>& targets, double vel) {
    (void)coord;
    if (axes.size() != targets.size()) return -1;

    m_interpolationDone[coord] = false;
    m_interpolationCoord.store(coord);

    double maxDist = 0;
    for (int i = 0; i < axes.size(); i++) {
        int ax = axes[i];
        if (!m_axes.contains(ax)) continue;
        double dist = qAbs(targets[i] - m_axes[ax].position);
        if (dist > maxDist) maxDist = dist;
    }

    if (maxDist < 1e-9) {
        m_interpolationDone[coord] = true;
        return 0;
    }

    TrajectoryConstraints constraints;
    constraints.maxVelocity = vel;
    constraints.maxAcceleration = m_defaultAccel;
    constraints.maxJerk = m_defaultJerk;

    int masterAxis = axes.first();
    double startPos = m_axes.value(masterAxis).position;
    double endPos = targets.first();

    TrajectoryResult result = TrajectoryPlanner::generateSevenSegmentTrajectory(
        startPos, endPos, 0.0, 0.0, constraints, 0.005);

    if (!result.isValid) {
        for (int i = 0; i < axes.size(); i++) {
            m_axes[axes[i]].position = targets[i];
        }
        m_interpolationDone[coord] = true;
        return 0;
    }

    int n = result.points.size();
    for (int i = 0; i < n; i++) {
        double frac = qAbs(endPos - startPos) > 1e-9
            ? (result.points[i].position - startPos) / (endPos - startPos)
            : 0.0;

        for (int j = 0; j < axes.size(); j++) {
            int ax = axes[j];
            double s0 = m_axes[ax].position;
            double s1 = targets[j];
            m_axes[ax].position = s0 + frac * (s1 - s0);
            m_axes[ax].velocity = result.points[i].velocity * (s1 - s0) / (endPos - startPos);
        }

        if (i > 0) {
            double dt = result.points[i].time - result.points[i-1].time;
            if (dt > 0) QThread::msleep(static_cast<unsigned long>(dt * 1000.0));
        }

        QCoreApplication::processEvents(QEventLoop::AllEvents, 1);
    }

    for (int i = 0; i < axes.size(); i++) {
        m_axes[axes[i]].position = targets[i];
        m_axes[axes[i]].velocity = 0.0;
    }

    m_interpolationDone[coord] = true;
    return 0;
}

short SimulationEngine::arcInterpolation(int coord, const QList<int>& axes,
                                         const QList<double>& targets,
                                         double radius, int dir, double vel) {
    (void)coord;
    (void)axes;
    (void)targets;
    (void)radius;
    (void)dir;
    (void)vel;
    return 0;
}

short SimulationEngine::stopInterpolation(int coord) {
    m_interpolationDone[coord] = true;
    return 0;
}

bool SimulationEngine::isInterpolationDone(int coord) {
    return m_interpolationDone.value(coord, true);
}

const TrajectoryResult& SimulationEngine::lastTrajectory(int axis) const {
    if (!m_axes.contains(axis)) {
        static const TrajectoryResult s_empty;
        return s_empty;
    }
    return m_axes[axis].lastTraj;
}

short SimulationEngine::simulateMotion(int axis, double startPos, double endPos,
                                       double vel, double accel, double jerk) {
    if (!m_axes.contains(axis)) return -1;

    SimAxisState& st = m_axes[axis];
    st.isMoving = true;

    TrajectoryConstraints constraints;
    constraints.maxVelocity = vel;
    constraints.maxAcceleration = accel;
    constraints.maxJerk = jerk;
    constraints.cycleTime = 0.001;

    TrajectoryResult result = TrajectoryPlanner::generateSevenSegmentTrajectory(
        startPos, endPos, 0.0, 0.0, constraints, 0.002);

    st.lastTraj = result;

    if (!result.isValid) {
        st.position = endPos;
        st.velocity = 0.0;
        st.acceleration = 0.0;
        st.jerk = 0.0;
        st.isMoving = false;
        return -2;
    }

    emit trajectoryGenerated(axis, result);

    playbackTrajectory(axis, result);

    st.position = endPos;
    st.velocity = 0.0;
    st.acceleration = 0.0;
    st.jerk = 0.0;
    st.isMoving = false;

    emit stateUpdated(axis);
    return 0;
}

void SimulationEngine::playbackTrajectory(int axis, const TrajectoryResult& result) {
    SimAxisState& st = m_axes[axis];
    int nPoints = result.points.size();

    QElapsedTimer timer;
    timer.start();

    for (int i = 0; i < nPoints; i++) {
        const MotionPoint& pt = result.points[i];

        qint64 targetElapsed = static_cast<qint64>(pt.time * 1000.0);
        qint64 elapsed = timer.elapsed();
        qint64 remaining = targetElapsed - elapsed;
        if (remaining > 0) {
            QThread::msleep(static_cast<unsigned long>(remaining));
        }

        st.position = pt.position;
        st.velocity = pt.velocity;
        st.acceleration = pt.acceleration;
        st.jerk = pt.jerk;

        emit stateUpdated(axis);
        QCoreApplication::processEvents(QEventLoop::AllEvents, 1);
    }
}