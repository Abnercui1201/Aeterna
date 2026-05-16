#ifndef SYSTEMSTATE_H
#define SYSTEMSTATE_H

#include <QString>

/**
 * @brief 系统运行状态 (PackML风格)
 */
enum class SystemState {
    Aborted = 0,
    Aborting,
    Clearing,
    Complete,
    Completing,
    Held,
    Holding,
    Idle,
    Resetting,
    Starting,
    Stopped,
    Stopping,
    Suspended,
    Suspending,
    Unholding,
    Unsuspending,
    Execute
};

/**
 * @brief 系统执行模式
 */
enum class SystemMode {
    Manual = 0,
    Auto,
    SemiAuto,
    Maintenance
};

/**
 * @brief 辅助函数：状态转字符串
 */
inline QString stateToString(SystemState state) {
    switch (state) {
        case SystemState::Aborted: return "Aborted";
        case SystemState::Aborting: return "Aborting";
        case SystemState::Clearing: return "Clearing";
        case SystemState::Complete: return "Complete";
        case SystemState::Completing: return "Completing";
        case SystemState::Held: return "Held";
        case SystemState::Holding: return "Holding";
        case SystemState::Idle: return "Idle";
        case SystemState::Resetting: return "Resetting";
        case SystemState::Starting: return "Starting";
        case SystemState::Stopped: return "Stopped";
        case SystemState::Stopping: return "Stopping";
        case SystemState::Suspended: return "Suspended";
        case SystemState::Suspending: return "Suspending";
        case SystemState::Unholding: return "Unholding";
        case SystemState::Unsuspending: return "Unsuspending";
        case SystemState::Execute: return "Execute";
        default: return "Unknown";
    }
}

#endif // SYSTEMSTATE_H
