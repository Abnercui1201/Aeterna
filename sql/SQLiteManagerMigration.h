#ifndef SQLITEMANAGER_MIGRATION_H
#define SQLITEMANAGER_MIGRATION_H

#include "SQLiteDatabaseManager.h"
#include "sqlitemanager.h"
#include "SystemRepository.h"
#include "PlcDataRepository.h"
#include <QObject>

// 迁移辅助类 - 帮助从旧版SQLiteManager迁移到新架构
class SQLiteManagerMigration : public QObject {
    Q_OBJECT
    
public:
    explicit SQLiteManagerMigration(QObject* parent = nullptr);
    ~SQLiteManagerMigration();
    
    // 替换单例实例
    static void replaceSQLiteManager();
    
    // 获取SQLiteManager单例实例（向后兼容，内部使用新架构）
    static SQLiteManager* getInstance();
    
    // 获取SQLiteManagerMigration实例
    static SQLiteManagerMigration* getInstanceMigration();
    
    // 从旧架构迁移数据
    bool migrateFromOldManager(SQLiteManager* oldManager);
    
    // 初始化数据库
    bool init();
    
private:
    static SQLiteManagerMigration* instance;
    SQLiteDatabaseManager* dbManager;
    SystemRepository* systemRepo;
    PlcDataRepository* plcDataRepo;
    
    // 旧版SQLiteManager包装方法
    bool saveSystemParams(const QVariantMap& params);
    QVariantMap loadSystemParams();
    
    // 内部使用的真实SQLiteManager实例
    SQLiteManager* sqliteManager;
};

#endif // SQLITEMANAGER_MIGRATION_H 