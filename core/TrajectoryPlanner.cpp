#include "TrajectoryPlanner.h"

TrajectoryPlanner::AccelProfile TrajectoryPlanner::computeAccelProfile(double vp, double A_max, double J_max) {
    AccelProfile ap;
    ap.v_peak = vp;

    double v_jj = A_max * A_max / J_max;

    if (vp > v_jj + 1e-12) {
        ap.T1 = A_max / J_max;
        ap.T3 = ap.T1;
        ap.T2 = (vp - v_jj) / A_max;
    } else {
        ap.T1 = std::sqrt(vp / J_max);
        ap.T2 = 0.0;
        ap.T3 = ap.T1;
    }

    double v1   = J_max * ap.T1 * ap.T1 / 2.0;
    double s1   = J_max * ap.T1 * ap.T1 * ap.T1 / 6.0;
    double Aeff = (ap.T2 > 0) ? A_max : J_max * ap.T1;
    double v2   = v1 + Aeff * ap.T2;
    double s2   = v1 * ap.T2 + Aeff * ap.T2 * ap.T2 / 2.0;
    double s3   = v2 * ap.T3 + Aeff * ap.T3 * ap.T3 / 2.0
                  - J_max * ap.T3 * ap.T3 * ap.T3 / 6.0;
    ap.S = s1 + s2 + s3;

    return ap;
}

SevenSegmentParams TrajectoryPlanner::calculateSevenSegmentParams(
    double startPos, double endPos,
    double startVel,
    double endVel,
    const TrajectoryConstraints& constraints)
{
    (void)startVel;
    (void)endVel;

    SevenSegmentParams params;
    params.isValid = false;

    double distance = endPos - startPos;
    double dir = (distance >= 0) ? 1.0 : -1.0;
    distance = std::abs(distance);

    if (distance < 1e-15) {
        params.isValid = true;
        params.totalTime = 0.0;
        params.peakVelocity = 0.0;
        return params;
    }

    double V_max = constraints.maxVelocity;
    double A_max = constraints.maxAcceleration;
    double J_max = constraints.maxJerk;

    if (V_max <= 0 || A_max <= 0 || J_max <= 0) return params;

    AccelProfile apMax = computeAccelProfile(V_max, A_max, J_max);
    double S_total_full = 2.0 * apMax.S;

    double T4 = 0.0;
    AccelProfile ap = apMax;

    if (distance >= S_total_full - 1e-9) {
        T4 = (distance - S_total_full) / V_max;
        T4 = std::max(0.0, T4);
    } else {
        double lo = 0.0, hi = V_max;
        for (int iter = 0; iter < 60; ++iter) {
            double vm = (lo + hi) * 0.5;
            AccelProfile ap_try = computeAccelProfile(vm, A_max, J_max);
            if (2.0 * ap_try.S > distance) {
                hi = vm;
            } else {
                lo = vm;
            }
            if (hi - lo < 1e-12) break;
        }
        ap = computeAccelProfile((lo + hi) * 0.5, A_max, J_max);
        T4 = 0.0;
    }

    params.T1 = ap.T1;
    params.T2 = ap.T2;
    params.T3 = ap.T3;
    params.T4 = T4;
    params.T5 = ap.T3;
    params.T6 = ap.T2;
    params.T7 = ap.T1;

    params.peakVelocity = ap.v_peak * dir;
    params.totalTime = params.T1 + params.T2 + params.T3
                     + params.T4
                     + params.T5 + params.T6 + params.T7;
    params.isValid = true;

    return params;
}

MotionPoint TrajectoryPlanner::evaluateTrajectoryAtTime(
    const SevenSegmentParams& params,
    double t,
    double startPos,
    double startVel,
    const TrajectoryConstraints& constraints)
{
    MotionPoint result;
    result.time = t;

    if (!params.isValid) {
        result.position = startPos;
        result.velocity = startVel;
        return result;
    }

    double J   = constraints.maxJerk;
    double dir = (params.peakVelocity >= 0) ? 1.0 : -1.0;

    const double Tseg[7] = {
        params.T1, params.T2, params.T3, params.T4,
        params.T5, params.T6, params.T7
    };

    double pos = startPos;
    double vel = startVel;
    double acc = 0.0;
    double jrk = 0.0;

    double t_cum = 0.0;

    const double seg_jerk[7] = {
         J * dir,
         0.0,
        -J * dir,
         0.0,
        -J * dir,
         0.0,
         J * dir
    };

    for (int seg = 0; seg < 7; ++seg) {
        double dT = Tseg[seg];
        if (dT < 1e-15) continue;

        double pos_s = pos;
        double vel_s = vel;
        double acc_s = acc;
        double jrk_s = seg_jerk[seg];

        if (t <= t_cum + dT + 1e-12) {
            double dt = t - t_cum;
            dt = std::max(0.0, std::min(dt, dT));

            jrk = jrk_s;
            acc = acc_s  + jrk_s * dt;
            vel = vel_s  + acc_s  * dt + 0.5 * jrk_s * dt * dt;
            pos = pos_s  + vel_s  * dt + 0.5 * acc_s  * dt * dt
                + (1.0/6.0) * jrk_s * dt * dt * dt;

            result.jerk         = jrk;
            result.acceleration = acc;
            result.velocity     = vel;
            result.position     = pos;
            return result;
        }

        double dt = dT;
        acc += jrk_s * dt;
        vel += acc_s * dt + 0.5 * jrk_s * dt * dt;
        pos += vel_s * dt + 0.5 * acc_s * dt * dt
            + (1.0/6.0) * jrk_s * dt * dt * dt;

        t_cum += dT;
    }

    result.jerk         = 0.0;
    result.acceleration = 0.0;
    result.velocity     = vel;
    result.position     = pos;
    return result;
}

TrajectoryResult TrajectoryPlanner::generateSevenSegmentTrajectory(
    double startPos, double endPos,
    double startVel,
    double endVel,
    const TrajectoryConstraints& constraints,
    double sampleInterval)
{
    TrajectoryResult result;

    result.params = calculateSevenSegmentParams(
        startPos, endPos, startVel, endVel, constraints);

    if (!result.params.isValid) {
        result.isValid = false;
        result.errorMessage = "无法计算有效的七段速轨迹参数";
        return result;
    }

    double totalT = result.params.totalTime;

    if (totalT < 1e-12) {
        MotionPoint pt;
        pt.time     = 0.0;
        pt.position = startPos;
        pt.velocity = startVel;
        result.points.append(pt);
        result.isValid = true;
        return result;
    }

    double si = (sampleInterval > 0) ? sampleInterval : constraints.cycleTime;
    if (si <= 0) si = 0.001;

    int nSamples = static_cast<int>(totalT / si) + 2;
    result.points.reserve(nSamples);

    for (double t = 0.0; t <= totalT + si * 0.5; t += si) {
        double tc = std::min(t, totalT);
        MotionPoint pt = evaluateTrajectoryAtTime(
            result.params, tc, startPos, startVel, constraints);
        result.points.append(pt);
        if (tc >= totalT) break;
    }

    if (result.points.isEmpty() ||
        std::abs(result.points.last().time - totalT) > si * 0.1) {
        MotionPoint ptEnd = evaluateTrajectoryAtTime(
            result.params, totalT, startPos, startVel, constraints);
        result.points.append(ptEnd);
    }

    result.isValid = true;
    return result;
}

SevenSegmentParams TrajectoryPlanner::timeOptimalPlanning(
    double distance,
    const TrajectoryConstraints& constraints)
{
    return calculateSevenSegmentParams(0.0, std::abs(distance), 0.0, 0.0, constraints);
}

bool TrajectoryPlanner::validateTrajectoryConstraints(
    const QVector<MotionPoint>& points,
    const TrajectoryConstraints& constraints,
    double tol)
{
    for (const auto& pt : points) {
        if (std::abs(pt.velocity)     > constraints.maxVelocity     + tol) return false;
        if (std::abs(pt.acceleration) > constraints.maxAcceleration + tol) return false;
        if (std::abs(pt.jerk)         > constraints.maxJerk         + tol) return false;
    }
    return true;
}