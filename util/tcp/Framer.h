#pragma once

#include <QByteArray>

// PLC命令分帧器：按0x0d0a（\r\n）分帧，避免TCP粘包/拆包
// 上层命令内容内部仍使用"_,"作为字段分隔符
class Framer {
public:
    Framer() = default;

    // 追加原始数据到缓冲区，限制大小防止内存泄漏
    void append(const QByteArray &data) {
        buffer_.append(data);
        
        // 防止缓冲区无限增长，超过1MB时清空（可能是格式错误的数据）
        const int MAX_BUFFER_SIZE = 1024 * 1024; // 1MB
        if (buffer_.size() > MAX_BUFFER_SIZE) {
            buffer_.clear();
        }
    }

    // 尝试提取一帧（以0x0d0a结尾），成功则返回true并输出帧内容（不含\r\n）
    bool tryExtractFrame(QByteArray &outFrame) {
        // 查找 \r\n 序列
        int idx = buffer_.indexOf("\r\n");
        if (idx < 0) {
            return false;
        }
        outFrame = buffer_.left(idx);
        buffer_.remove(0, idx + 2); // 移除 \r\n (2字节)
        return true;
    }

    // 清空缓冲
    void clear() { buffer_.clear(); }
    
    // 获取当前缓冲区大小（用于调试内存使用）
    int bufferSize() const { return buffer_.size(); }

private:
    QByteArray buffer_;
};


