#ifndef ALARMDEFS_H
#define ALARMDEFS_H

#include <QString>
#include <cstdint>

enum class AlarmLevel {
    Notice      = 0,  // 普通报警：仅提示，不影响运行
    Warning     = 1,  // 警告：需要关注，但可继续
    AlarmNoStop = 2,  // 严重报警：需要停止当前工位，进入 Resetting 状态
    AlarmStop   = 3,  // 致命报警：系统级急停，需要全面复位
};

// 报警恢复策略
enum class AlarmRecoveryStrategy {
    AutoClear = 0,    // 自动清除（普通报警）
    ManualClear = 1,  // 手动清除（警告）
    Resetting = 2,    // 需要工位复位（严重报警）
    SystemReset = 3,  // 需要系统级复位（致命报警）
};

inline AlarmRecoveryStrategy getRecoveryStrategyForLevel(AlarmLevel level) {
    switch (level) {
        case AlarmLevel::Notice:      return AlarmRecoveryStrategy::AutoClear;
        case AlarmLevel::Warning:     return AlarmRecoveryStrategy::ManualClear;
        case AlarmLevel::AlarmNoStop: return AlarmRecoveryStrategy::Resetting;
        case AlarmLevel::AlarmStop:   return AlarmRecoveryStrategy::SystemReset;
        default:                      return AlarmRecoveryStrategy::ManualClear;
    }
}

enum class AlarmState {
    Active       = 0,
    Acknowledged = 1,
    Cleared      = 2,
};

enum class AlarmCategory {
    MOTION,
    IO,
    COMMUNICATION,
    SAFETY,
    SYSTEM,
};

struct AlarmCodeInfo {
    AlarmLevel level;
    AlarmCategory category;
    QString message;
};

struct AlarmRecord {
    int64_t     id = 0;
    AlarmLevel  level = AlarmLevel::Notice;
    int         code = 0;
    QString     station;
    QString     message;
    AlarmState  state = AlarmState::Active;
    int64_t     raisedAt = 0;
    int64_t     ackedAt = 0;
    int64_t     clearedAt = 0;
    QString     ackedBy;

    AlarmRecord() = default;
    
    AlarmRecord(int64_t id_, AlarmLevel level_, int code_, const QString& station_, 
                const QString& message_, AlarmState state_, int64_t raisedAt_,
                int64_t ackedAt_, int64_t clearedAt_, const QString& ackedBy_)
        : id(id_), level(level_), code(code_), station(station_), message(message_),
          state(state_), raisedAt(raisedAt_), ackedAt(ackedAt_), clearedAt(clearedAt_),
          ackedBy(ackedBy_) {}
};

#endif