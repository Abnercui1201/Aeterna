#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>

class TcpServer : public QObject {
    Q_OBJECT
public:
    explicit TcpServer(QObject *parent = nullptr) : QObject(parent), server_(new QTcpServer(this)) {
        connect(server_, &QTcpServer::newConnection, this, &TcpServer::onNewConnection);
    }

    bool listen(const QHostAddress &addr, quint16 port) {
        if (!server_->listen(addr, port)) {
            emit errorOccurred(server_->errorString());
            return false;
        }
        return true;
    }

    void close() {
        for (auto *c : clients_) {
            c->disconnectFromHost();
            c->deleteLater();
        }
        clients_.clear();
        server_->close();
        emit closed();
    }

signals:
    void clientConnected(const QString &peer, quint16 port);
    void clientDisconnected(const QString &peer, quint16 port);
    void dataReceived(const QByteArray &data);
    void errorOccurred(const QString &message);
    void closed();

private slots:
    void onNewConnection() {
        while (server_->hasPendingConnections()) {
            QTcpSocket *sock = server_->nextPendingConnection();
            clients_.append(sock);
            emit clientConnected(sock->peerAddress().toString(), sock->peerPort());
            connect(sock, &QTcpSocket::readyRead, this, [this, sock]() { emit dataReceived(sock->readAll()); });
            connect(sock, &QTcpSocket::disconnected, this, [this, sock]() {
                emit clientDisconnected(sock->peerAddress().toString(), sock->peerPort());
                clients_.removeAll(sock);
                sock->deleteLater();
            });
            connect(sock, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
                    this, [this, sock](QAbstractSocket::SocketError){ emit errorOccurred(sock->errorString()); });
        }
    }

private:
    QTcpServer *server_;
    QList<QTcpSocket*> clients_;
};


