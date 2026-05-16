#include "SQLiteConnectionFactory.h"
#include <QDir>
#include <QDebug>
#include <QFile>
#include <QSqlError>
#include <QSqlQuery>

// 初始化静态实例
SQLiteConnectionFactory* SQLiteConnectionFactory::instance = nullptr;

// 获取单例实例
SQLiteConnectionFactory* SQLiteConnectionFactory::getInstance()
{
    if (!instance) {
        instance = new SQLiteConnectionFactory();
    }
    return instance;
}

// 构造函数
SQLiteConnectionFactory::SQLiteConnectionFactory(QObject* parent)
    : QObject(parent)
{
}

// 析构函数
SQLiteConnectionFactory::~SQLiteConnectionFactory()
{
    closeAllConnections();
}

// 获取连接名
QString SQLiteConnectionFactory::getConnectionName(DBType dbType) const
{
    switch (dbType) {
        case DBType::System: return "SystemDB";
        case DBType::PlcData: return "PlcDataDB";
        case DBType::Parameters: return "ParametersDB";
        default: return "UnknownDB";
    }
}

// 获取数据库文件名
QString SQLiteConnectionFactory::getDatabaseFileName(DBType dbType) const
{
    switch (dbType) {
        case DBType::System: return "system.db";
        case DBType::PlcData: return "plcdata.db";
        case DBType::Parameters: return "parameters.db";
        default: return "unknown.db";
    }
}

// 获取数据库文件路径
QString SQLiteConnectionFactory::getDatabasePath(DBType dbType) const
{
    // 创建数据目录的绝对路径
    QDir appDir = QDir::current();
    QString dataDirPath = appDir.absoluteFilePath("data");
    QDir dataDir(dataDirPath);
    
    // 确保数据目录存在
    if (!dataDir.exists()) {
        dataDir.mkpath(".");
    }
    
    // 返回数据库文件的绝对路径
    return QDir::toNativeSeparators(dataDir.absoluteFilePath(getDatabaseFileName(dbType)));
}

// 获取连接
QSqlDatabase SQLiteConnectionFactory::getConnection(DBType dbType)
{
    QMutexLocker locker(&mutex);
    
    // 检查连接是否存在并且打开
    if (connections.contains(dbType) && connections[dbType].isOpen()) {
        return connections[dbType];
    }
    
    // 如果连接不存在或未打开，创建新连接
    if (createConnection(dbType)) {
        return connections[dbType];
    }
    
    // 如果创建失败，返回无效连接
    return QSqlDatabase();
}

// 创建连接
bool SQLiteConnectionFactory::createConnection(DBType dbType)
{
    QMutexLocker locker(&mutex);
    
    try {
        qDebug() << "创建数据库连接: " << static_cast<int>(dbType);
        
        // 创建数据目录
        QDir dataDir("./data");
        if (!dataDir.exists()) {
            qDebug() << "数据目录不存在，尝试创建...";
            if (!dataDir.mkpath(".")) {
                lastError = QString("无法创建数据目录: %1").arg(dataDir.absolutePath());
                qDebug() << lastError;
                return false;
            }
            qDebug() << "数据目录创建成功: " << dataDir.absolutePath();
            
            // 确保新创建的目录有正确的权限
            QFile::setPermissions(
                dataDir.absolutePath(),
                QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | 
                QFile::ReadUser | QFile::WriteUser | QFile::ExeUser
            );
        }
        
        // 确保目录有写入权限
        if (!dataDir.isReadable() || !QFileInfo(dataDir.absolutePath()).isWritable()) {
            lastError = QString("数据目录不可读写: %1").arg(dataDir.absolutePath());
            qDebug() << lastError;
            
            // 尝试修复目录权限
            qDebug() << "尝试修复数据目录权限...";
            QFile::setPermissions(
                dataDir.absolutePath(),
                QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | 
                QFile::ReadUser | QFile::WriteUser | QFile::ExeUser
            );
            
            if (!dataDir.isReadable() || !QFileInfo(dataDir.absolutePath()).isWritable()) {
                qDebug() << "修复数据目录权限失败";
                return false;
            }
            qDebug() << "数据目录权限修复成功";
        }
        
        // 获取连接名和文件路径
        QString connectionName = getConnectionName(dbType);
        QString dbPath = getDatabasePath(dbType);
        
        qDebug() << "数据库连接名:" << connectionName << "路径:" << dbPath;
        
        // 如果已存在相同连接名的数据库连接，先移除它
        if (QSqlDatabase::contains(connectionName)) {
            qDebug() << "数据库连接已存在，先移除旧连接";
            QSqlDatabase::removeDatabase(connectionName);
            connections.remove(dbType);  // 确保我们的映射也被更新
        }
        
        // 检查文件权限
        QFileInfo dbFileInfo(dbPath);
        if (dbFileInfo.exists()) {
            // 如果文件存在但不可写
            if (!dbFileInfo.isWritable()) {
                qDebug() << "数据库文件存在但不可写: " << dbPath;
                
                // 尝试修改文件权限
                QFile dbFile(dbPath);
                qDebug() << "尝试修改文件权限...";
                if (!QFile::setPermissions(
                        dbPath,
                        QFile::ReadOwner | QFile::WriteOwner | 
                        QFile::ReadUser | QFile::WriteUser
                    )) {
                    qDebug() << "修改文件权限失败，尝试删除文件";
                }
                
                // 如果文件仍然不可写，尝试删除它
                if (!QFileInfo(dbPath).isWritable()) {
                    qDebug() << "尝试删除并重新创建不可写的数据库文件:" << dbPath;
                    if (dbFile.exists() && !dbFile.remove()) {
                        lastError = QString("数据库文件存在但不可写且无法删除: %1, 错误: %2")
                                        .arg(dbPath)
                                        .arg(dbFile.errorString());
                        qDebug() << lastError;
                        return false;
                    }
                    qDebug() << "旧的数据库文件删除成功";
                }
            }
        }
        
        // 设置数据库连接
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
        db.setDatabaseName(dbPath);
        
        // 设置连接选项，提高稳定性
        db.setConnectOptions("QSQLITE_OPEN_URI;QSQLITE_BUSY_TIMEOUT=5000");
        
        // 打开数据库连接
        qDebug() << "尝试打开数据库: " << dbPath;
        if (!db.open()) {
            lastError = QString("无法打开数据库 %1: %2").arg(getDatabaseFileName(dbType)).arg(db.lastError().text());
            qDebug() << lastError;
            
            // 尝试诊断和恢复
            qDebug() << "诊断数据库打开失败原因...";
            QFileInfo recoverFileInfo(dbPath);
            if (recoverFileInfo.exists()) {
                qDebug() << "文件存在，权限状态: 可读=" << recoverFileInfo.isReadable() 
                         << " 可写=" << recoverFileInfo.isWritable();
                
                // 如果文件已损坏，尝试删除重建
                QFile recoverFile(dbPath);
                if (recoverFile.exists()) {
                    qDebug() << "尝试删除可能已损坏的数据库文件...";
                    if (recoverFile.remove()) {
                        qDebug() << "删除成功，重新尝试创建数据库...";
                        db.setDatabaseName(dbPath);
                        if (!db.open()) {
                            lastError = QString("恢复后仍无法打开数据库 %1: %2").arg(getDatabaseFileName(dbType)).arg(db.lastError().text());
                            qDebug() << lastError;
                            return false;
                        }
                    } else {
                        qDebug() << "无法删除数据库文件: " << recoverFile.errorString();
                    }
                }
            } else {
                qDebug() << "文件不存在，检查目录权限: " << dataDir.absolutePath();
            }
            
            // 如果恢复失败，返回失败
            if (!db.isOpen()) {
                return false;
            }
        }
        
        qDebug() << "数据库连接成功打开";
        
        // 保存数据库连接
        connections[dbType] = db;
        
        // 执行简单查询验证连接
        QSqlQuery query(db);
        if (!query.exec("PRAGMA journal_mode=WAL")) {
            qDebug() << "警告: 无法设置数据库日志模式:" << query.lastError().text();
            // 继续执行，不将其视为致命错误
        }
        
        // 设置数据库文件的权限，确保它可读写
        QFile::setPermissions(
            dbPath, 
            QFile::ReadOwner | QFile::WriteOwner | 
            QFile::ReadUser | QFile::WriteUser
        );
        
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("创建数据库连接异常: %1").arg(e.what());
        qDebug() << lastError;
        return false;
    }
    catch (...) {
        lastError = "创建数据库连接时发生未知异常";
        qDebug() << lastError;
        return false;
    }
}

// 关闭连接
void SQLiteConnectionFactory::closeConnection(DBType dbType)
{
    QMutexLocker locker(&mutex);
    
    if (connections.contains(dbType)) {
        QString connectionName = connections[dbType].connectionName();
        // 先关闭并让所有引用在局部作用域内析构
        if (!connectionName.isEmpty() && QSqlDatabase::contains(connectionName)) {
            {
                QSqlDatabase db = QSqlDatabase::database(connectionName);
                if (db.isOpen()) db.close();
            }
            connections.remove(dbType);
            // 所有引用析构后再移除连接
            QSqlDatabase::removeDatabase(connectionName);
        } else {
            connections.remove(dbType);
        }
        qDebug() << "关闭数据库连接: " << static_cast<int>(dbType);
    }
}

// 关闭所有连接
void SQLiteConnectionFactory::closeAllConnections()
{
    QMutexLocker locker(&mutex);
    
    qDebug() << "关闭所有数据库连接";
    // 先收集所有连接名，避免在遍历时修改容器
    QList<QString> names;
    for (auto it = connections.begin(); it != connections.end(); ++it) {
        names.append(it.value().connectionName());
    }
    connections.clear();

    for (const QString &connectionName : names) {
        if (!connectionName.isEmpty() && QSqlDatabase::contains(connectionName)) {
            {
                QSqlDatabase db = QSqlDatabase::database(connectionName);
                if (db.isOpen()) db.close();
            }
            QSqlDatabase::removeDatabase(connectionName);
        }
    }
}

// 检查连接是否打开
bool SQLiteConnectionFactory::isConnectionOpen(DBType dbType) const
{
    QMutexLocker locker(&mutex);
    return connections.contains(dbType) && connections[dbType].isOpen();
}

// 获取最后的错误
QString SQLiteConnectionFactory::getLastError() const
{
    return lastError;
} 