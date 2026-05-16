#include "SQLiteManagerMigration.h"
#include <QDebug>
#include <QMutex>
#include <QMutexLocker>

// 静态实例初始化
SQLiteManagerMigration* SQLiteManagerMigration::instance = nullptr;
static QMutex instanceMutex;

// 构造函数
SQLiteManagerMigration::SQLiteManagerMigration(QObject* parent)
    : QObject(parent)
{
    // 创建新版SQLiteManager内部组件
    dbManager = new SQLiteDatabaseManager(this);
    systemRepo = new SystemRepository(dbManager, this);
    plcDataRepo = new PlcDataRepository(dbManager, this);
    
    // 创建一个兼容层的SQLiteManager对象
    sqliteManager = new SQLiteManager(this);
    
    // 不要在构造函数中初始化数据库，等待主动调用init()
    qDebug() << "SQLiteManagerMigration构造完成，等待初始化...";
}

// 析构函数
SQLiteManagerMigration::~SQLiteManagerMigration()
{
    dbManager->close();
}

// 替换单例实例
void SQLiteManagerMigration::replaceSQLiteManager()
{
    QMutexLocker locker(&instanceMutex);
    
    try {
        qDebug() << "replaceSQLiteManager: 开始创建实例...";
        if (!instance) {
            qDebug() << "replaceSQLiteManager: 实例为空，创建新实例";
            instance = new SQLiteManagerMigration();
            qDebug() << "replaceSQLiteManager: 实例创建成功";
        } else {
            qDebug() << "replaceSQLiteManager: 实例已存在，无需创建";
        }
        qDebug() << "replaceSQLiteManager: 完成";
    }
    catch (const std::exception& e) {
        qDebug() << "replaceSQLiteManager异常:" << e.what();
    }
    catch (...) {
        qDebug() << "replaceSQLiteManager未知异常";
    }
}

// 获取SQLiteManager单例实例（向后兼容，内部使用新架构）
SQLiteManager* SQLiteManagerMigration::getInstance()
{
    QMutexLocker locker(&instanceMutex);
    
    if (!instance) {
        qDebug() << "getInstance: 实例为空，创建新实例";
        instance = new SQLiteManagerMigration();
        qDebug() << "getInstance: 实例创建成功";
    }
    return instance->sqliteManager;
}

// 获取SQLiteManagerMigration实例
SQLiteManagerMigration* SQLiteManagerMigration::getInstanceMigration()
{
    QMutexLocker locker(&instanceMutex);
    
    if (!instance) {
        qDebug() << "getInstanceMigration: 实例为空，创建新实例";
        instance = new SQLiteManagerMigration();
        qDebug() << "getInstanceMigration: 实例创建成功";
    }
    return instance;
}

// 初始化数据库
bool SQLiteManagerMigration::init()
{
    try {
        qDebug() << "SQLiteManagerMigration::init: 开始初始化...";
        
        // 确保数据库已初始化
        qDebug() << "SQLiteManagerMigration::init: 调用dbManager->init()";
        bool result = dbManager->init();
        
        if (!result) {
            qDebug() << "SQLiteManagerMigration::init: 数据库初始化失败:" << dbManager->getLastError();
        } else {
            qDebug() << "SQLiteManagerMigration::init: 数据库初始化成功";
        }
        
        return result;
    }
    catch (const std::exception& e) {
        qDebug() << "SQLiteManagerMigration::init 异常:" << e.what();
        return false;
    }
    catch (...) {
        qDebug() << "SQLiteManagerMigration::init 未知异常";
        return false;
    }
}

// 从旧架构迁移数据
bool SQLiteManagerMigration::migrateFromOldManager(SQLiteManager* oldManager)
{
    qDebug() << "开始从旧版SQLiteManager迁移数据...";
    
    bool success = true;
    
    try {
        // 迁移系统参数
        QVariantMap systemParams = oldManager->loadSystemParams();
        if (!systemParams.isEmpty()) {
            qDebug() << "迁移系统参数...";
            if (!systemRepo->saveSystemParams(systemParams)) {
                qDebug() << "系统参数迁移失败: " << systemRepo->getLastError();
                success = false;
            }
        }
        
        // 这里可以添加更多的迁移步骤，如字段值、字段属性等
        
        qDebug() << "数据迁移" << (success ? "成功" : "部分失败");
        return success;
    }
    catch (const std::exception& e) {
        qDebug() << "数据迁移异常: " << e.what();
        return false;
    }
    catch (...) {
        qDebug() << "数据迁移未知异常";
        return false;
    }
}

// 保存系统参数（兼容旧版API）
bool SQLiteManagerMigration::saveSystemParams(const QVariantMap& params)
{
    return systemRepo->saveSystemParams(params);
}

// 加载系统参数（兼容旧版API）
QVariantMap SQLiteManagerMigration::loadSystemParams()
{
    return systemRepo->loadSystemParams();
} 