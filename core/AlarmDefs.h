#ifndef ALARMDEFS_H
#define ALARMDEFS_H

#include <QString>
#include <cstdint>

enum class AlarmLevel {
    Notice      = 0,
    Warning     = 1,
    AlarmNoStop = 2,
    AlarmStop   = 3,
};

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