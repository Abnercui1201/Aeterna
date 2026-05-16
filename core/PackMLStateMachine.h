#ifndef PACKMLSTATEMACHINE_H
#define PACKMLSTATEMACHINE_H

#include <QObject>
#include <QString>
#include <atomic>
#include <mutex>
#include <functional>

enum class PackMLState {
    Idle = 0,
    Stopped = 1,
    Starting = 2,
    Execute = 3,
    Completing = 4,
    Complete = 5,
    Holding = 6,
    Held = 7,
    Unholding = 8,
    Suspending = 9,
    Suspended = 10,
    Unsuspending = 11,
    Stopping = 12,
    Aborting = 13,
    Aborted = 14,
    Clearing = 15,
    Offline = 16,
    NotStarted = 17
};

enum class PackMLCommand {
    Start = 0,
    Enable = 1,
    Disable = 2,
    Stop = 3,
    Abort = 4,
    Clear = 5,
    Hold = 6,
    Unhold = 7,
    Suspend = 8,
    Unsuspend = 9,
    Reset = 10
};

class PackMLStateMachine {
public:
    using StateChangeCallback = std::function<void(PackMLState, PackMLState)>;

    PackMLStateMachine() : m_currentState(PackMLState::NotStarted) {}

    PackMLState getState() const { return m_currentState.load(); }

    void setStateChangeCallback(StateChangeCallback callback) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_callback = callback;
    }

    bool canTransition(PackMLCommand cmd) const;
    bool transition(PackMLCommand cmd);

    const char* stateToString(PackMLState state) const;
    const char* commandToString(PackMLCommand cmd) const;

    bool isRunning() const {
        PackMLState s = m_currentState.load();
        return s == PackMLState::Starting || s == PackMLState::Execute ||
               s == PackMLState::Completing;
    }

    bool isSuspended() const {
        PackMLState s = m_currentState.load();
        return s == PackMLState::Suspended || s == PackMLState::Suspending ||
               s == PackMLState::Unsuspending;
    }

    bool isHeld() const {
        PackMLState s = m_currentState.load();
        return s == PackMLState::Held || s == PackMLState::Holding ||
               s == PackMLState::Unholding;
    }

private:
    void changeState(PackMLState newState);

    std::atomic<PackMLState> m_currentState;
    std::mutex m_mutex;
    StateChangeCallback m_callback;
};

inline bool PackMLStateMachine::canTransition(PackMLCommand cmd) const {
    PackMLState current = m_currentState.load();

    switch (cmd) {
        case PackMLCommand::Start:
            return current == PackMLState::Idle ||
                   current == PackMLState::Complete ||
                   current == PackMLState::Stopped;

        case PackMLCommand::Enable:
            return current == PackMLState::Stopped ||
                   current == PackMLState::Aborted ||
                   current == PackMLState::Offline ||
                   current == PackMLState::NotStarted;

        case PackMLCommand::Disable:
            return current == PackMLState::Idle;

        case PackMLCommand::Stop:
            return current == PackMLState::Starting ||
                   current == PackMLState::Execute ||
                   current == PackMLState::Completing ||
                   current == PackMLState::Complete ||
                   current == PackMLState::Held ||
                   current == PackMLState::Suspended ||
                   current == PackMLState::Idle;

        case PackMLCommand::Abort:
            return current != PackMLState::Aborting &&
                   current != PackMLState::Aborted &&
                   current != PackMLState::Clearing &&
                   current != PackMLState::Offline;

        case PackMLCommand::Clear:
            return current == PackMLState::Aborted;

        case PackMLCommand::Hold:
            return current == PackMLState::Starting ||
                   current == PackMLState::Execute;

        case PackMLCommand::Unhold:
            return current == PackMLState::Held;

        case PackMLCommand::Suspend:
            return current == PackMLState::Starting ||
                   current == PackMLState::Execute ||
                   current == PackMLState::Held;

        case PackMLCommand::Unsuspend:
            return current == PackMLState::Suspended;

        case PackMLCommand::Reset:
            return current == PackMLState::Complete;

        default:
            return false;
    }
}

inline bool PackMLStateMachine::transition(PackMLCommand cmd) {
    std::lock_guard<std::mutex> lock(m_mutex);
    PackMLState current = m_currentState.load();

    if (!canTransition(cmd)) {
        return false;
    }

    switch (cmd) {
        case PackMLCommand::Start:
            if (current == PackMLState::Idle ||
                current == PackMLState::Complete ||
                current == PackMLState::Stopped) {
                changeState(PackMLState::Starting);
                return true;
            }
            break;

        case PackMLCommand::Enable:
            changeState(PackMLState::Idle);
            return true;

        case PackMLCommand::Disable:
            changeState(PackMLState::Stopped);
            return true;

        case PackMLCommand::Stop:
            changeState(PackMLState::Stopping);
            return true;

        case PackMLCommand::Abort:
            changeState(PackMLState::Aborting);
            return true;

        case PackMLCommand::Clear:
            changeState(PackMLState::Stopped);
            return true;

        case PackMLCommand::Hold:
            changeState(PackMLState::Holding);
            return true;

        case PackMLCommand::Unhold:
            changeState(PackMLState::Unholding);
            return true;

        case PackMLCommand::Suspend:
            changeState(PackMLState::Suspending);
            return true;

        case PackMLCommand::Unsuspend:
            changeState(PackMLState::Unsuspending);
            return true;

        case PackMLCommand::Reset:
            if (current == PackMLState::Complete) {
                changeState(PackMLState::Idle);
                return true;
            }
            break;
    }

    return false;
}

inline void PackMLStateMachine::changeState(PackMLState newState) {
    PackMLState oldState = m_currentState.load();
    m_currentState.store(newState);
    if (m_callback) {
        m_callback(oldState, newState);
    }
}

inline const char* PackMLStateMachine::stateToString(PackMLState state) const {
    switch (state) {
        case PackMLState::Idle: return "Idle";
        case PackMLState::Stopped: return "Stopped";
        case PackMLState::Starting: return "Starting";
        case PackMLState::Execute: return "Execute";
        case PackMLState::Completing: return "Completing";
        case PackMLState::Complete: return "Complete";
        case PackMLState::Holding: return "Holding";
        case PackMLState::Held: return "Held";
        case PackMLState::Unholding: return "Unholding";
        case PackMLState::Suspending: return "Suspending";
        case PackMLState::Suspended: return "Suspended";
        case PackMLState::Unsuspending: return "Unsuspending";
        case PackMLState::Stopping: return "Stopping";
        case PackMLState::Aborting: return "Aborting";
        case PackMLState::Aborted: return "Aborted";
        case PackMLState::Clearing: return "Clearing";
        case PackMLState::Offline: return "Offline";
        case PackMLState::NotStarted: return "NotStarted";
        default: return "Unknown";
    }
}

inline const char* PackMLStateMachine::commandToString(PackMLCommand cmd) const {
    switch (cmd) {
        case PackMLCommand::Start: return "Start";
        case PackMLCommand::Enable: return "Enable";
        case PackMLCommand::Disable: return "Disable";
        case PackMLCommand::Stop: return "Stop";
        case PackMLCommand::Abort: return "Abort";
        case PackMLCommand::Clear: return "Clear";
        case PackMLCommand::Hold: return "Hold";
        case PackMLCommand::Unhold: return "Unhold";
        case PackMLCommand::Suspend: return "Suspend";
        case PackMLCommand::Unsuspend: return "Unsuspend";
        case PackMLCommand::Reset: return "Reset";
        default: return "Unknown";
    }
}

#endif
