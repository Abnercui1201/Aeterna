#ifndef FIXEDPARAMTABLE_H
#define FIXEDPARAMTABLE_H

#include <cstring>
#include <atomic>

enum class ParamDataType : uint8_t {
    BOOL,
    INT,
    DOUBLE,
    STRING
};

struct ParamSlot {
    char name[32];
    ParamDataType type;
    double value;
    char unit[8];
    std::atomic<bool> dirty{false};
};

template <size_t MaxParams = 64>
class FixedParamTable {
public:
    FixedParamTable() { m_version.store(0); }

    int findIndex(const char* name) const {
        for (size_t i = 0; i < MaxParams; i++) {
            if (strcmp(m_slots[i].name, name) == 0)
                return static_cast<int>(i);
        }
        return -1;
    }

    void define(int index, const char* name, ParamDataType type,
                double defaultVal, const char* unit) {
        if (index < 0 || index >= (int)MaxParams) return;
        strncpy(m_slots[index].name, name, 31);
        m_slots[index].name[31] = '\0';
        m_slots[index].type = type;
        m_slots[index].value = defaultVal;
        strncpy(m_slots[index].unit, unit, 7);
        m_slots[index].unit[7] = '\0';
        m_slots[index].dirty.store(false);
    }

    void set(int index, double value) {
        if (index < 0 || index >= (int)MaxParams) return;
        m_slots[index].value = value;
        m_slots[index].dirty.store(true);
        m_version.fetch_add(1);
    }

    double get(int index) const {
        if (index < 0 || index >= (int)MaxParams) return 0.0;
        return m_slots[index].value;
    }

    double get(const char* name) const {
        int idx = findIndex(name);
        return (idx >= 0) ? m_slots[idx].value : 0.0;
    }

    bool isDirty(int index) const {
        if (index < 0 || index >= (int)MaxParams) return false;
        return m_slots[index].dirty.load();
    }

    void clearDirty(int index) {
        if (index < 0 || index >= (int)MaxParams) return;
        m_slots[index].dirty.store(false);
    }

    uint32_t version() const { return m_version.load(); }

    size_t capacity() const { return MaxParams; }

private:
    ParamSlot m_slots[MaxParams];
    std::atomic<uint32_t> m_version;
};

#endif