#ifndef TRAJECTORYPLANNER_H
#define TRAJECTORYPLANNER_H

#include <QVector>
#include <QString>
#include <cmath>
#include <algorithm>

struct TrajectoryConstraints {
    double maxVelocity = 100.0;
    double maxAcceleration = 50.0;
    double maxJerk = 500.0;
    double cycleTime = 0.001;
};

struct MotionPoint {
    double time = 0.0;
    double position = 0.0;
    double velocity = 0.0;
    double acceleration = 0.0;
    double jerk = 0.0;
};

struct SevenSegmentParams {
    double T1 = 0;
    double T2 = 0;
    double T3 = 0;
    double T4 = 0;
    double T5 = 0;
    double T6 = 0;
    double T7 = 0;
    double totalTime = 0;
    double peakVelocity = 0;
    bool isValid = false;

    enum class SegmentType {
        AccelJerkPos = 1,
        AccelConst = 2,
        AccelJerkNeg = 3,
        ConstVel = 4,
        DecelJerkNeg = 5,
        DecelConst = 6,
        DecelJerkPos = 7
    };
};

struct TrajectoryResult {
    QVector<MotionPoint> points;
    SevenSegmentParams params;
    bool isValid = false;
    QString errorMessage;
};

class TrajectoryPlanner {
public:
    static SevenSegmentParams calculateSevenSegmentParams(
        double startPos, double endPos,
        double startVel = 0.0,
        double endVel = 0.0,
        const TrajectoryConstraints& constraints = TrajectoryConstraints());

    static TrajectoryResult generateSevenSegmentTrajectory(
        double startPos, double endPos,
        double startVel = 0.0,
        double endVel = 0.0,
        const TrajectoryConstraints& constraints = TrajectoryConstraints(),
        double sampleInterval = 0.001);

    static MotionPoint evaluateTrajectoryAtTime(
        const SevenSegmentParams& params,
        double t, double startPos, double startVel,
        const TrajectoryConstraints& constraints);

    static SevenSegmentParams timeOptimalPlanning(
        double distance,
        const TrajectoryConstraints& constraints);

    static bool validateTrajectoryConstraints(
        const QVector<MotionPoint>& points,
        const TrajectoryConstraints& constraints,
        double tol = 1e-6);

    static double sign(double x) {
        if (x > 1e-12) return 1.0;
        if (x < -1e-12) return -1.0;
        return 0.0;
    }

    static double clamp(double value, double minVal, double maxVal) {
        return std::max(minVal, std::min(maxVal, value));
    }

private:
    struct AccelProfile {
        double T1, T2, T3;
        double S;
        double v_peak;
    };

    static AccelProfile computeAccelProfile(double vp, double A_max, double J_max);
};

#endif