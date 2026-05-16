#ifndef ALARMMANAGER_H
#define ALARMMANAGER_H

#include <QObject>
#include <QList>
#include <QMap>
#include <QMutex>
#include <atomic>
#include <chrono>
#include "core/AlarmDefs.h"

class AlarmManager : public QObject {
    Q_OBJECT
public:
    explicit AlarmManager(QObject* parent = nullptr) : QObject(parent) {}

    void registerAlarmCode(int code, AlarmLevel level, AlarmCategory category, const QString& message) {
        QMutexLocker locker(&m_mutex);
        AlarmCodeInfo info;
        info.level = level;
        info.category = category;
        info.message = message;
        m_alarmCodes[code] = info;
    }

    int64_t raiseAlarm(int code, const QString& station, const QString& customMessage) {
        QMutexLocker locker(&m_mutex);

        int64_t id = m_nextId++;
        int64_t now = getTimestampMs();

        auto it = m_alarmCodes.find(code);
        AlarmLevel level = AlarmLevel::Notice;
        QString message;

        if (it != m_alarmCodes.end()) {
            level = it->level;
            message = it->message;
        }

        if (!customMessage.isEmpty()) {
            message = customMessage;
        }

        if (level == AlarmLevel::AlarmStop) {
            m_stopRequested.store(true);
        }

        m_records.prepend(AlarmRecord{id, level, code, station, message,
                                       AlarmState::Active, now, 0, 0, ""});

        while (m_records.size() > 5000) {
            m_records.removeLast();
        }

        locker.unlock();
        emit alarmRaised(id, code, level, station, message);
        return id;
    }

    int64_t raise(int code, const QString& station, const QString& message = "") {
        return raiseAlarm(code, station, message);
    }

    void acknowledge(int64_t alarmId, const QString& operatorName) {
        QMutexLocker locker(&m_mutex);
        for (auto& record : m_records) {
            if (record.id == alarmId) {
                record.state = AlarmState::Acknowledged;
                record.ackedAt = getTimestampMs();
                record.ackedBy = operatorName;
                locker.unlock();
                emit alarmAcknowledged(alarmId, operatorName);
                return;
            }
        }
    }

    void clearAlarm(int64_t alarmId) {
        QMutexLocker locker(&m_mutex);
        for (auto& record : m_records) {
            if (record.id == alarmId) {
                record.state = AlarmState::Cleared;
                record.clearedAt = getTimestampMs();
                locker.unlock();
                emit alarmCleared(alarmId);
                return;
            }
        }
    }

    QList<AlarmRecord> activeAlarms() const {
        QMutexLocker locker(&m_mutex);
        QList<AlarmRecord> active;
        for (const auto& record : m_records) {
            if (record.state == AlarmState::Active || record.state == AlarmState::Acknowledged) {
                active.append(record);
            }
        }
        return active;
    }

    QList<AlarmRecord> history(int limit = 100) const {
        QMutexLocker locker(&m_mutex);
        QList<AlarmRecord> result;
        int count = 0;
        for (const auto& record : m_records) {
            if (count >= limit) break;
            result.append(record);
            count++;
        }
        return result;
    }

    bool hasActiveStopAlarm() const {
        QMutexLocker locker(&m_mutex);
        for (const auto& record : m_records) {
            if (record.level == AlarmLevel::AlarmStop &&
                (record.state == AlarmState::Active || record.state == AlarmState::Acknowledged)) {
                return true;
            }
        }
        return false;
    }

    bool isStopRequested() const { return m_stopRequested.load(); }
    void clearStopRequest() { m_stopRequested.store(false); }

signals:
    void alarmRaised(int64_t id, int code, AlarmLevel level, const QString& station, const QString& message);
    void alarmAcknowledged(int64_t id, const QString& operatorName);
    void alarmCleared(int64_t id);

private:
    int64_t getTimestampMs() const {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    QMap<int, AlarmCodeInfo> m_alarmCodes;
    QList<AlarmRecord> m_records;
    mutable QMutex m_mutex;
    std::atomic<bool> m_stopRequested{false};
    std::atomic<int64_t> m_nextId{1};
};

#endif