#pragma once

#include <QObject>
#include "util/tcp/TcpClient.h"
#include "util/tcp/Framer.h"
#include "util/TcpCommandConsumer.h"

// 将TCP接收(生产)与命令消费(解析+持久化对接)整合
class TcpPlcModule : public QObject {
    Q_OBJECT
public:
    explicit TcpPlcModule(QObject *parent = nullptr)
        : QObject(parent), client_(new TcpClient(this)), consumer_(new TcpCommandConsumer(this))
    {
        connect(client_, &TcpClient::connected, this, &TcpPlcModule::connected);
        connect(client_, &TcpClient::disconnected, this, &TcpPlcModule::disconnected);
        connect(client_, &TcpClient::errorOccurred, this, &TcpPlcModule::errorOccurred);
        connect(client_, &TcpClient::dataReceived, this, &TcpPlcModule::onBytes);

        // 将解析信号对接到日志，后续再接入数据库服务
        connect(consumer_, &TcpCommandConsumer::parsedLogInfo, this, &TcpPlcModule::logInfo);
        connect(consumer_, &TcpCommandConsumer::parsedLogError, this, &TcpPlcModule::logError);
        connect(consumer_, &TcpCommandConsumer::parsedLogWarn, this, &TcpPlcModule::logWarn);
        connect(consumer_, &TcpCommandConsumer::parsedLogDebug, this, &TcpPlcModule::logDebug);
    }

    void start(const QString &host, quint16 port) {
        consumer_->start();
        client_->connectToHost(host, port);
    }

    void stop() {
        client_->disconnectFromHost();
        consumer_->stop();
        framer_.clear();
    }

    // 发送原始命令（用于气缸等上层功能直接发帧）
    qint64 sendCommand(const QByteArray &data) {
        if (!client_) return -1;
        return client_->send(data);
    }

    // 简单公开只读访问，便于上层集中接线
    TcpCommandConsumer* consumer() const { return consumer_; }

signals:
    void connected();
    void disconnected();
    void errorOccurred(const QString &message);
    // 先打通日志，数据持久化将在下一步对接
    void logInfo(const QString &text);
    void logError(const QString &text);
    void logWarn(const QString &text);
    void logDebug(const QString &text);

private slots:
    void onBytes(const QByteArray &bytes) {
        framer_.append(bytes);
        QByteArray frame;
        while (framer_.tryExtractFrame(frame)) {
            consumer_->enqueue(frame);
        }
    }

private:
    TcpClient *client_;
    Framer framer_;
    TcpCommandConsumer *consumer_;
};


