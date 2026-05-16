#ifndef ATOMICCHANNELTABLE_H
#define ATOMICCHANNELTABLE_H

#include <cstring>
#include <cstdint>
#include <atomic>

enum class ChannelMode : uint8_t {
    Passthrough     = 0,
    DoubleHandshake = 1,
    Queue           = 2,
    RequestResponse = 3,
};

struct ChannelSlot {
    char name[48];
    ChannelMode mode;
    uint8_t dataType;
    double data[32];
    std::atomic<uint8_t> request{0};
    std::atomic<uint8_t> ack{0};
    std::atomic<uint64_t> sequence{0};
    std::atomic<uint64_t> timestamp{0};

    void writePos3D(double x, double y, double z) {
        data[0] = x; data[1] = y; data[2] = z;
        sequence.fetch_add(1);
        request.store(1);
    }

    void readPos3D(double& x, double& y, double& z) const {
        x = data[0]; y = data[1]; z = data[2];
    }

    void writeBool(bool val) {
        data[0] = val ? 1.0 : 0.0;
        sequence.fetch_add(1);
        if (mode == ChannelMode::DoubleHandshake)
            request.store(1);
    }

    bool readBool() const {
        return data[0] != 0.0;
    }

    void writeInt(int val) {
        data[0] = static_cast<double>(val);
        sequence.fetch_add(1);
        if (mode == ChannelMode::DoubleHandshake)
            request.store(1);
    }

    int readInt() const {
        return static_cast<int>(data[0]);
    }

    void writeDouble(double val) {
        data[0] = val;
        sequence.fetch_add(1);
        if (mode == ChannelMode::DoubleHandshake)
            request.store(1);
    }

    double readDouble() const { return data[0]; }

    void acknowledge() { ack.store(1); }
    void clearHandshake() { request.store(0); ack.store(0); }
    bool hasNewData() const { return request.load() == 1; }
    bool isAcknowledged() const { return ack.load() == 1; }
};

class AtomicChannelTable {
public:
    static constexpr size_t MAX_CHANNELS = 256;

    AtomicChannelTable() { memset(m_slots, 0, sizeof(m_slots)); }

    ChannelSlot* find(const char* name) {
        for (size_t i = 0; i < MAX_CHANNELS; i++) {
            if (strcmp(m_slots[i].name, name) == 0)
                return &m_slots[i];
        }
        return nullptr;
    }

    const ChannelSlot* find(const char* name) const {
        for (size_t i = 0; i < MAX_CHANNELS; i++) {
            if (strcmp(m_slots[i].name, name) == 0)
                return &m_slots[i];
        }
        return nullptr;
    }

    ChannelSlot* allocate(const char* name, ChannelMode mode, uint8_t dataType) {
        for (size_t i = 0; i < MAX_CHANNELS; i++) {
            if (m_slots[i].name[0] == '\0') {
                strncpy(m_slots[i].name, name, 47);
                m_slots[i].name[47] = '\0';
                m_slots[i].mode = mode;
                m_slots[i].dataType = dataType;
                memset(m_slots[i].data, 0, sizeof(m_slots[i].data));
                return &m_slots[i];
            }
        }
        return nullptr;
    }

    void reset() { memset(m_slots, 0, sizeof(m_slots)); }

private:
    ChannelSlot m_slots[MAX_CHANNELS];
};

#endif