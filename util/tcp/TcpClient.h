#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QHostAddress>

class TcpClient : public QObject {
    Q_OBJECT
public:
    explicit TcpClient(QObject *parent = nullptr) : QObject(parent), socket_(new QTcpSocket(this)) {
        connect(socket_, &QTcpSocket::connected, this, &TcpClient::connected);
        connect(socket_, &QTcpSocket::disconnected, this, &TcpClient::disconnected);
        connect(socket_, &QTcpSocket::readyRead, this, &TcpClient::onReadyRead);
        connect(socket_, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
                this, &TcpClient::onError);
    }

    void connectToHost(const QString &host, quint16 port) {
        socket_->connectToHost(host, port);
    }

    void disconnectFromHost() { socket_->disconnectFromHost(); }

    bool isConnected() const { return socket_->state() == QAbstractSocket::ConnectedState; }

    qint64 send(const QByteArray &data) { return socket_->write(data); }

signals:
    void connected();
    void disconnected();
    void dataReceived(const QByteArray &data);
    void errorOccurred(const QString &message);

private slots:
    void onReadyRead() { emit dataReceived(socket_->readAll()); }
    void onError(QAbstractSocket::SocketError) { emit errorOccurred(socket_->errorString()); }

private:
    QTcpSocket *socket_;
};


