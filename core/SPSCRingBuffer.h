#ifndef SPSCRINGBUFFER_H
#define SPSCRINGBUFFER_H

#include <atomic>

template <typename T>
class SPSCRingBuffer {
public:
    static constexpr size_t N = 256;

    SPSCRingBuffer() {
        m_writeIdx.store(0);
        m_readIdx.store(0);
    }

    bool write(const T& item) {
        size_t w = m_writeIdx.load();
        size_t next = (w + 1) % N;
        if (next == m_readIdx.load())
            return false;
        m_buffer[w] = item;
        m_writeIdx.store(next);
        return true;
    }

    bool read(T& item) {
        size_t r = m_readIdx.load();
        if (r == m_writeIdx.load())
            return false;
        item = m_buffer[r];
        m_readIdx.store((r + 1) % N);
        return true;
    }

    T readLatest() {
        T latest{};
        size_t r = m_readIdx.load();
        size_t w = m_writeIdx.load();
        if (r == w) return latest;
        while (r != w) {
            latest = m_buffer[r];
            r = (r + 1) % N;
        }
        m_readIdx.store(r);
        return latest;
    }

    size_t available() const {
        size_t w = m_writeIdx.load();
        size_t r = m_readIdx.load();
        return (w >= r) ? (w - r) : (N - r + w);
    }

private:
    T m_buffer[N];
    std::atomic<size_t> m_writeIdx;
    std::atomic<size_t> m_readIdx;
};

#endif