#include "sqlitemanager.h"
#include "../util/LogHandler.h"
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QApplication>

// 静态实例
static SQLiteManager* instance = nullptr;

// 获取单例实例
SQLiteManager* SQLiteManager::getInstance()
{
    if (!instance) {
        instance = new SQLiteManager();
    }
    return instance;
}

// 构造函数
SQLiteManager::SQLiteManager(QObject* parent)
    : QObject(parent)
{
    // 初始化表创建标志
    for (int i = 0; i < 3; i++) {
        tablesInitialized[static_cast<DBType>(i)] = false;
    }
}

// 析构函数
SQLiteManager::~SQLiteManager()
{
    close();
}

// 获取数据库连接名
QString SQLiteManager::getConnectionName(DBType dbType) const
{
    switch (dbType) {
        case DBType::System: return "SystemDB";
        case DBType::PlcData: return "PlcDataDB";
        case DBType::Parameters: return "ParametersDB";
        default: return "UnknownDB";
    }
}

// 获取数据库文件名
QString SQLiteManager::getDatabaseFileName(DBType dbType) const
{
    switch (dbType) {
        case DBType::System: return "system.db";
        case DBType::PlcData: return "plcdata.db";
        case DBType::Parameters: return "parameters.db";
        default: return "unknown.db";
    }
}

// 初始化所有数据库
bool SQLiteManager::init()
{
    bool success = true;
    
    // 初始化系统数据库
    if (!initDatabase(DBType::System, getDatabaseFileName(DBType::System))) {
        qDebug() << "系统数据库初始化失败";
        success = false;
    }
    
    // 初始化PLC数据库
    if (!initDatabase(DBType::PlcData, getDatabaseFileName(DBType::PlcData))) {
        qDebug() << "PLC数据库初始化失败";
        success = false;
    }
    
    // 初始化参数数据库
    if (!initDatabase(DBType::Parameters, getDatabaseFileName(DBType::Parameters))) {
        qDebug() << "参数数据库初始化失败";
        success = false;
    }
    
    return success;
}

// 初始化数据库连接
bool SQLiteManager::initDatabase(DBType dbType, const QString& dbName)
{
    QMutexLocker locker(&mutex);
    qDebug() << "=== 开始初始化数据库 ===" << static_cast<int>(dbType) << "文件名:" << dbName;
    
    // 检查数据库是否已经初始化
    if (databases.contains(dbType) && databases[dbType].isOpen() && tablesInitialized[dbType]) {
        qDebug() << "数据库已经初始化，跳过: " << static_cast<int>(dbType);
        return true;
    }
    
    try {
        // 创建数据目录
        QDir dataDir("./data");
        if (!dataDir.exists()) {
            qDebug() << "数据目录不存在，尝试创建...";
            if (!dataDir.mkpath(".")) {
                lastError = "无法创建数据目录";
                qDebug() << lastError;
                return false;
            }
            qDebug() << "数据目录创建成功";
        }
        
        // 获取连接名
        QString connectionName = getConnectionName(dbType);
        qDebug() << "数据库连接名:" << connectionName;
        
        // 如果已存在相同连接名的数据库连接，先移除它
        if (QSqlDatabase::contains(connectionName)) {
            qDebug() << "数据库连接已存在，先移除旧连接";
            QSqlDatabase::removeDatabase(connectionName);
            databases.remove(dbType);  // 确保我们的映射也被更新
        }
        
        // 设置数据库连接
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
        
        // 确保数据目录存在并可写
        QString dbPath = QDir::toNativeSeparators("./data/" + dbName);
        qDebug() << "数据库路径:" << dbPath;
        
        // 确保文件可写
        QFile dbFile(dbPath);
        if (dbFile.exists() && !dbFile.isWritable()) {
            qDebug() << "数据库文件存在但不可写，尝试修复: " << dbPath;
            
            // 先尝试修改文件权限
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
                    lastError = QString("数据库文件存在但不可写且无法删除: %1").arg(dbPath);
                    qDebug() << lastError;
                    return false;
                }
                qDebug() << "旧的数据库文件删除成功";
            }
        }
        
        db.setDatabaseName(dbPath);
        
        // 关闭连接池和日志记录以减少冲突
        db.setConnectOptions("QSQLITE_OPEN_URI;QSQLITE_BUSY_TIMEOUT=5000");
        
        // 打开数据库连接
        qDebug() << "尝试打开数据库: " << dbPath;
        if (!db.open()) {
            lastError = QString("无法打开数据库 %1: %2").arg(dbName).arg(db.lastError().text());
            qDebug() << lastError;
            return false;
        }
        qDebug() << "数据库连接成功打开";
        
        // 保存数据库连接
        databases[dbType] = db;
        
        // 执行一个简单查询以验证连接
        QSqlQuery query(db);
        if (!query.exec("PRAGMA journal_mode=WAL")) {
            lastError = QString("无法设置数据库日志模式: %1").arg(query.lastError().text());
            qDebug() << lastError;
            // 继续执行，不将其视为致命错误
        }
        
        // 标记表已初始化，避免递归调用
        tablesInitialized[dbType] = true;
        
        // 确保创建必要的表
        qDebug() << "开始创建必要的表";
        bool tablesCreated = createRequiredTables(dbType);
        
        // 确保数据库连接保持打开状态
        if (!db.isOpen()) {
            lastError = QString("数据库连接已意外关闭: %1").arg(dbName);
            qDebug() << lastError;
            return false;
        }
        
        qDebug() << "数据库初始化成功: " << dbName << "表创建状态:" << tablesCreated;
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("初始化数据库异常: %1").arg(e.what());
        qDebug() << lastError;
        return false;
    }
    catch (...) {
        lastError = "初始化数据库时发生未知异常";
        qDebug() << lastError;
        return false;
    }
}

// 创建必要的表
bool SQLiteManager::createRequiredTables(DBType dbType)
{
    // 检查是否已经初始化过
    if (tablesInitialized[dbType]) {
        qDebug() << "表已经初始化过，跳过创建: " << static_cast<int>(dbType);
        return true;
    }
    
    qDebug() << "开始创建必要的表，数据库类型:" << static_cast<int>(dbType);
    try {
        bool result = false;
        
        switch (dbType) {
            case DBType::System:
                qDebug() << "  准备创建System数据库表";
                // 系统数据库表
                if (!tableExists(dbType, "properties")) {
                    qDebug() << "  properties表不存在，开始创建...";
                    QVector<ColumnDef> propertiesColumns;
                    
                    ColumnDef idCol;
                    idCol.name = "id";
                    idCol.type = "INTEGER PRIMARY KEY AUTOINCREMENT";
                    
                    ColumnDef nameCol;
                    nameCol.name = "name";
                    nameCol.type = "TEXT";
                    nameCol.isNotNull = true;
                    nameCol.isUnique = true;
                    
                    ColumnDef valueCol;
                    valueCol.name = "value";
                    valueCol.type = "TEXT";
                    
                    ColumnDef timestampCol;
                    timestampCol.name = "timestamp";
                    timestampCol.type = "DATETIME";
                    timestampCol.isNotNull = true;
                    
                    propertiesColumns.append(idCol);
                    propertiesColumns.append(nameCol);
                    propertiesColumns.append(valueCol);
                    propertiesColumns.append(timestampCol);
                    
                    qDebug() << "  准备调用createTable";
                    if (!createTable(dbType, "properties")) {
                        lastError = "创建properties表失败: " + lastError;
                        qDebug() << lastError;
                        return false;
                    }
                    qDebug() << "  properties表创建成功";
                }
                result = true;
                break;
                
            case DBType::PlcData:
                qDebug() << "  准备创建PlcData数据库表";
                result = true;
                
                // PLC数据库表
                // 创建field_values表
                if (!tableExists(dbType, "field_values")) {
                    qDebug() << "  field_values表不存在，开始创建...";
                    QVector<ColumnDef> fieldValuesColumns;
                    
                    ColumnDef idCol;
                    idCol.name = "id";
                    idCol.type = "INTEGER PRIMARY KEY AUTOINCREMENT";
                    
                    ColumnDef fieldNameCol;
                    fieldNameCol.name = "field_name";
                    fieldNameCol.type = "TEXT";
                    fieldNameCol.isNotNull = true;
                    
                    ColumnDef valueCol;
                    valueCol.name = "value";
                    valueCol.type = "TEXT";
                    
                    ColumnDef timestampCol;
                    timestampCol.name = "timestamp";
                    timestampCol.type = "DATETIME";
                    timestampCol.isNotNull = true;
                    
                    fieldValuesColumns.append(idCol);
                    fieldValuesColumns.append(fieldNameCol);
                    fieldValuesColumns.append(valueCol);
                    fieldValuesColumns.append(timestampCol);
                    
                    qDebug() << "  准备调用createTable创建field_values";
                    if (!createTable(dbType, "field_values")) {
                        lastError = "创建field_values表失败: " + lastError;
                        qDebug() << lastError;
                        result = false;
                        break;
                    }
                    qDebug() << "  field_values表创建成功";
                }
                
                // 创建field_properties表
                if (result && !tableExists(dbType, "field_properties")) {
                    qDebug() << "  field_properties表不存在，开始创建...";
                    QVector<ColumnDef> fieldPropertiesColumns;
                    
                    ColumnDef tableNameCol;
                    tableNameCol.name = "table_name";
                    tableNameCol.type = "TEXT";
                    tableNameCol.isNotNull = true;
                    
                    ColumnDef fieldNameCol;
                    fieldNameCol.name = "field_name";
                    fieldNameCol.type = "TEXT";
                    fieldNameCol.isNotNull = true;
                    
                    ColumnDef propNameCol;
                    propNameCol.name = "property_name";
                    propNameCol.type = "TEXT";
                    propNameCol.isNotNull = true;
                    
                    ColumnDef propValueCol;
                    propValueCol.name = "property_value";
                    propValueCol.type = "TEXT";
                    
                    ColumnDef timestampCol;
                    timestampCol.name = "timestamp";
                    timestampCol.type = "DATETIME";
                    timestampCol.isNotNull = true;
                    
                    fieldPropertiesColumns.append(tableNameCol);
                    fieldPropertiesColumns.append(fieldNameCol);
                    fieldPropertiesColumns.append(propNameCol);
                    fieldPropertiesColumns.append(propValueCol);
                    fieldPropertiesColumns.append(timestampCol);
                    
                    QStringList primaryKeys = {"table_name", "field_name"};
                    
                    qDebug() << "  准备调用createTableWithCompositePK创建field_properties";
                    if (!createTableWithCompositePK(dbType, "field_properties", fieldPropertiesColumns, primaryKeys)) {
                        lastError = "创建field_properties表失败: " + lastError;
                        qDebug() << lastError;
                        result = false;
                        break;
                    }
                    qDebug() << "  field_properties表创建成功";
                }
                
                // 创建alarms表
                if (result && !tableExists(dbType, "alarms")) {
                    qDebug() << "  alarms表不存在，开始创建...";
                    QVector<ColumnDef> alarmsColumns;
                    
                    ColumnDef idCol;
                    idCol.name = "id";
                    idCol.type = "INTEGER PRIMARY KEY AUTOINCREMENT";
                    
                    ColumnDef timestampCol;
                    timestampCol.name = "timestamp";
                    timestampCol.type = "DATETIME";
                    timestampCol.isNotNull = true;
                    
                    ColumnDef typeCol;
                    typeCol.name = "type";
                    typeCol.type = "TEXT";
                    typeCol.isNotNull = true;
                    
                    ColumnDef locationCol;
                    locationCol.name = "location";
                    locationCol.type = "TEXT";
                    
                    ColumnDef valueCol;
                    valueCol.name = "value";
                    valueCol.type = "TEXT";
                    
                    ColumnDef levelCol;
                    levelCol.name = "level";
                    levelCol.type = "TEXT";
                    
                    ColumnDef ackCol;
                    ackCol.name = "acknowledged";
                    ackCol.type = "BOOLEAN";
                    ackCol.defaultValue = "0";
                    
                    alarmsColumns.append(idCol);
                    alarmsColumns.append(timestampCol);
                    alarmsColumns.append(typeCol);
                    alarmsColumns.append(locationCol);
                    alarmsColumns.append(valueCol);
                    alarmsColumns.append(levelCol);
                    alarmsColumns.append(ackCol);
                    
                    qDebug() << "  准备调用createTable创建alarms";
                    if (!createTable(dbType, "alarms")) {
                        lastError = "创建alarms表失败: " + lastError;
                        qDebug() << lastError;
                        result = false;
                        break;
                    }
                    qDebug() << "  alarms表创建成功";
                }
                break;
                
            case DBType::Parameters:
                qDebug() << "  准备创建Parameters数据库表";
                // 参数数据库表
                if (!tableExists(dbType, "parameters")) {
                    qDebug() << "  parameters表不存在，开始创建...";
                    QVector<ColumnDef> parametersColumns;
                    
                    ColumnDef idCol;
                    idCol.name = "id";
                    idCol.type = "INTEGER PRIMARY KEY AUTOINCREMENT";
                    
                    ColumnDef nameCol;
                    nameCol.name = "name";
                    nameCol.type = "TEXT";
                    nameCol.isNotNull = true;
                    nameCol.isUnique = true;
                    
                    ColumnDef categoryCol;
                    categoryCol.name = "category";
                    categoryCol.type = "TEXT";
                    
                    ColumnDef valueCol;
                    valueCol.name = "value";
                    valueCol.type = "TEXT";  // 改用TEXT替代BLOB
                    
                    ColumnDef defaultValueCol;
                    defaultValueCol.name = "default_value";
                    defaultValueCol.type = "TEXT"; // 改用TEXT替代BLOB
                    
                    ColumnDef unitCol;
                    unitCol.name = "unit";
                    unitCol.type = "TEXT";
                    
                    ColumnDef descriptionCol;
                    descriptionCol.name = "description";
                    descriptionCol.type = "TEXT";
                    
                    ColumnDef readOnlyCol;
                    readOnlyCol.name = "read_only";
                    readOnlyCol.type = "INTEGER";
                    
                    ColumnDef updateTimeCol;
                    updateTimeCol.name = "update_time";
                    updateTimeCol.type = "TEXT DEFAULT CURRENT_TIMESTAMP"; // 修改TIMESTAMP格式
                    
                    parametersColumns.append(idCol);
                    parametersColumns.append(nameCol);
                    parametersColumns.append(categoryCol);
                    parametersColumns.append(valueCol);
                    parametersColumns.append(defaultValueCol);
                    parametersColumns.append(unitCol);
                    parametersColumns.append(descriptionCol);
                    parametersColumns.append(readOnlyCol);
                    parametersColumns.append(updateTimeCol);
                    
                    qDebug() << "  准备调用createTable创建parameters";
                    if (!createTable(dbType, "parameters")) {
                        lastError = "创建parameters表失败: " + lastError;
                        qDebug() << lastError;
                        return false;
                    }
                    qDebug() << "  parameters表创建成功";
                }
                result = true;
                break;
                
            default:
                lastError = "未知的数据库类型";
                qDebug() << "  错误: " << lastError;
                return false;
        }
        
        qDebug() << "表创建完成，数据库类型:" << static_cast<int>(dbType);
        
        // 标记为已初始化
        if (result) {
            tablesInitialized[dbType] = true;
        }
        
        return result;
    }
    catch (const std::exception& e) {
        qDebug() << "创建表过程中发生异常:" << e.what();
        lastError = QString("创建表异常: %1").arg(e.what());
        return false;
    }
    catch (...) {
        qDebug() << "创建表过程中发生未知异常";
        lastError = "创建表过程中发生未知异常";
        return false;
    }
}

// 获取特定数据库连接
QSqlDatabase SQLiteManager::getDatabase(DBType dbType) const
{
    if (databases.contains(dbType)) {
        QSqlDatabase db = databases[dbType];
        
        // 检查连接是否有效
        if (!db.isValid() || !db.isOpen()) {
            qDebug() << "警告：获取的数据库连接无效或已关闭" << static_cast<int>(dbType);
        }
        
        return db;
    }
    
    // 返回一个无效的数据库连接
    qDebug() << "错误：尝试获取不存在的数据库连接" << static_cast<int>(dbType);
    return QSqlDatabase();
}

// 重新打开数据库如果已关闭
bool SQLiteManager::ensureConnectionOpen(DBType dbType, bool lockMutex)
{
    // 简化实现，避免死锁问题
    try {
        // 快速检查：如果数据库已打开且有效，直接返回成功
        if (databases.contains(dbType) && databases[dbType].isOpen()) {
            return true;
        }
        
        // 获取互斥锁（如果需要）
        QMutexLocker locker(lockMutex ? &mutex : nullptr);
        
        // 如果目标数据库已经初始化，检查它是否打开
        if (databases.contains(dbType)) {
            if (!databases[dbType].isOpen()) {
                // 尝试重新打开
                if (!databases[dbType].open()) {
                    qDebug() << "无法重新打开数据库:" << static_cast<int>(dbType);
                    // 尝试重新创建连接
                    initSingleDatabase(dbType);
                }
            }
        } else {
            // 数据库不存在，尝试初始化单个数据库
            initSingleDatabase(dbType);
        }
        
        // 再次检查数据库连接状态
        return databases.contains(dbType) && databases[dbType].isOpen();
    }
    catch (const std::exception& e) {
        qDebug() << "数据库连接异常:" << e.what();
        return false;
    }
    catch (...) {
        qDebug() << "数据库连接未知异常";
        return false;
    }
}

// 初始化所有数据库连接的辅助函数
void SQLiteManager::initAllDatabases()
{
    // 安全初始化所有数据库
    for (int i = 0; i < 3; i++) {
        DBType type = static_cast<DBType>(i);
        initSingleDatabase(type);
    }
}

// 初始化单个数据库的辅助函数
void SQLiteManager::initSingleDatabase(DBType dbType)
{
    QString connectionName = getConnectionName(dbType);
    QString dbPath = QDir::toNativeSeparators("./data/" + getDatabaseFileName(dbType));
    
    // 如果连接名已存在，先移除
    if (QSqlDatabase::contains(connectionName)) {
        if (databases.contains(dbType)) {
            databases[dbType] = QSqlDatabase();
        }
        QSqlDatabase::removeDatabase(connectionName);
    }
    
    // 创建新连接
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(dbPath);
    db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=3000");
    
    if (db.open()) {
        databases[dbType] = db;
        qDebug() << "成功打开数据库:" << dbPath;
    } else {
        qDebug() << "无法打开数据库:" << dbPath << db.lastError().text();
    }
}

// 关闭所有数据库
void SQLiteManager::close()
{
    QMutexLocker locker(&mutex);
    
    // 关闭所有数据库连接
    for (auto it = databases.begin(); it != databases.end(); ++it) {
        if (it.value().isOpen()) {
            it.value().close();
        }
    }
    
    // 清空数据库映射
    databases.clear();
}

// 关闭特定数据库连接
void SQLiteManager::closeDatabase(DBType dbType)
{
    QMutexLocker locker(&mutex);
    
    if (databases.contains(dbType)) {
        if (databases[dbType].isOpen()) {
            databases[dbType].close();
        }
        databases.remove(dbType);
    }
}

// 检查表是否存在
bool SQLiteManager::tableExists(DBType dbType, const QString& tableName)
{
    qDebug() << "检查表是否存在: " << tableName << " 数据库类型:" << static_cast<int>(dbType);
    
    try {
        // 确保数据库连接已打开
        if (!ensureConnectionOpen(dbType, false)) {
            lastError = "数据库未打开，无法检查表是否存在";
            qDebug() << lastError;
            return false;
        }
        
        if (!databases.contains(dbType)) {
            lastError = QString("未找到指定类型的数据库连接: %1").arg(static_cast<int>(dbType));
            qDebug() << lastError;
            return false;
        }
        
        qDebug() << "数据库连接状态: " << (databases[dbType].isOpen() ? "已打开" : "未打开");
        
        QSqlQuery query(databases[dbType]);
        query.prepare("SELECT name FROM sqlite_master WHERE type='table' AND name=?");
        query.addBindValue(tableName);
        
        if (!query.exec()) {
            lastError = QString("查询失败: %1").arg(query.lastError().text());
            qDebug() << lastError;
            return false;
        }
        
        bool exists = query.next();
        qDebug() << "表 " << tableName << (exists ? " 存在" : " 不存在");
        return exists;
    }
    catch (const std::exception& e) {
        lastError = QString("检查表是否存在时发生异常: %1").arg(e.what());
        qDebug() << lastError;
        return false;
    }
    catch (...) {
        lastError = "检查表是否存在时发生未知异常";
        qDebug() << lastError;
        return false;
    }
}

// 检查PlcData数据库中表是否存在
bool SQLiteManager::isTableExist(const QString& tableName)
{
    // 简化版本，默认检查PlcData数据库
    return tableExists(DBType::PlcData, tableName);
}

// 创建表
bool SQLiteManager::createTable(DBType dbType, const QString& tableName)
{
    QMutexLocker locker(&mutex);
    
    qDebug() << "创建表: " << tableName << " (数据库类型: " << static_cast<int>(dbType) << ")";
    
    // 确保数据库连接已打开
    if (!ensureConnectionOpen(dbType, false)) {
        lastError = "数据库未打开";
        qDebug() << "创建表失败: 数据库未打开";
        return false;
    }
    
    try {
        // 确认表不存在
        if (tableExists(dbType, tableName)) {
            qDebug() << "表已存在: " << tableName;
            return true; // 表已存在视为成功
        }
        
        // 将表名放入引号，避免关键字和特殊字符问题
        QString safeTableName = QString("'%1'").arg(tableName);
        
        // 根据不同的数据库类型创建不同的表结构
        QString createSql;
        
        if (dbType == DBType::PlcData) {
            // 创建PLC数据表 - 添加rowid作为主键，timestamp列以及id列
            createSql = QString("CREATE TABLE %1 ("
                               "rowid INTEGER PRIMARY KEY AUTOINCREMENT, "
                               "id INTEGER DEFAULT 1, "
                               "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP"
                               ")").arg(safeTableName);
            
            qDebug() << "PLC数据表SQL: " << createSql;
        }
        else if (dbType == DBType::System) {
            // 创建系统表 - 添加基本的ID和时间戳列
            createSql = QString("CREATE TABLE %1 ("
                               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                               "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP"
                               ")").arg(safeTableName);
            
            qDebug() << "系统表SQL: " << createSql;
        }
        else if (dbType == DBType::Parameters) {
            // 创建参数表 - 添加基本的ID和时间戳列
            createSql = QString("CREATE TABLE %1 ("
                               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                               "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP"
                               ")").arg(safeTableName);
            
            qDebug() << "参数表SQL: " << createSql;
        }
        else {
            throw std::runtime_error("未知的数据库类型");
        }
        
        QSqlQuery query(databases[dbType]);
        bool result = query.exec(createSql);
        
        if (!result) {
            lastError = QString("创建表失败: %1").arg(query.lastError().text());
            qDebug() << "SQL执行失败: " << lastError;
            return false;
        }
        
        qDebug() << "成功创建表: " << tableName;
        
        // 记录日志
        LogHandler::getInstance(nullptr)->info("成功创建表: " + tableName);
        
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("创建表异常: %1").arg(e.what());
        qDebug() << lastError;
        return false;
    }
}

// 创建复合主键表
bool SQLiteManager::createTableWithCompositePK(DBType dbType, const QString& tableName, 
                                         const QVector<ColumnDef>& columns, 
                                         const QStringList& primaryKeys)
{
    return createTable(dbType, tableName);
}

// 执行SQL语句
bool SQLiteManager::execQuery(DBType dbType, const QString& sql, QSqlQuery* queryOut)
{
    QMutexLocker locker(&mutex);
    qDebug() << "执行SQL语句: [" << static_cast<int>(dbType) << "] " << sql.left(100) << (sql.length() > 100 ? "..." : "");
    
    try {
        // 检查数据库连接是否有效
        if (!databases.contains(dbType)) {
            lastError = QString("未找到指定类型的数据库连接: %1").arg(static_cast<int>(dbType));
            qDebug() << lastError;
            return false;
        }
        
        // 检查连接是否打开
        QSqlDatabase& db = databases[dbType];
        if (!db.isOpen()) {
            qDebug() << "数据库连接未打开，尝试打开...";
            if (!db.open()) {
                lastError = QString("无法打开数据库连接: %1").arg(db.lastError().text());
                qDebug() << lastError;
                return false;
            }
        }
        
        // 使用直接构造查询的方式
        QSqlQuery query(db);
        query.setForwardOnly(true); // 减少内存使用
        
        // 执行SQL
        qDebug() << "直接执行SQL...";
        if (!query.exec(sql)) {
            lastError = tr("SQL错误: %1\n%2").arg(query.lastError().text()).arg(sql);
            qDebug() << lastError;
            return false;
        }
        
        // 复制结果（如果需要）
        if (queryOut) {
            *queryOut = query;
        }
        
        qDebug() << "SQL执行成功";
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("执行SQL异常: %1").arg(e.what());
        qDebug() << lastError;
        return false;
    }
    catch (...) {
        lastError = "执行SQL时发生未知异常";
        qDebug() << lastError;
        return false;
    }
}

// 保存配置值
bool SQLiteManager::saveConfigValue(const QString& key, const QVariant& value)
{
    QMutexLocker locker(&mutex);
    
    // 检查键是否为空
    if (key.isEmpty()) {
        lastError = tr("配置键不能为空");
        return false;
    }
    
    // 确保系统数据库连接已打开
    if (!ensureConnectionOpen(DBType::System, false)) {
        lastError = "数据库未打开，无法保存配置";
        qDebug() << lastError;
        return false;
    }
    
    QSqlQuery query(databases[DBType::System]);
    query.prepare("INSERT OR REPLACE INTO config_values (key, value, updated_at) VALUES (?, ?, CURRENT_TIMESTAMP)");
    query.addBindValue(key);
    query.addBindValue(value);
    
    if (!query.exec()) {
        lastError = tr("保存配置值失败: %1").arg(query.lastError().text());
        qDebug() << lastError;
        LogHandler::getInstance()->error(lastError);
        return false;
    }
    
    emit configChanged(key);
    return true;
}

// 获取配置值
QVariant SQLiteManager::getConfigValue(const QString& key, const QVariant& defaultValue)
{
    QMutexLocker locker(&mutex);
    
    if (key.isEmpty()) {
        return defaultValue;
    }
    
    // 确保系统数据库连接已打开
    if (!ensureConnectionOpen(DBType::System, false)) {
        lastError = "数据库未打开，无法获取配置";
        qDebug() << lastError;
        return defaultValue;
    }
    
    QSqlQuery query(databases[DBType::System]);
    query.prepare("SELECT value FROM config_values WHERE key = ?");
    query.addBindValue(key);
    
    if (query.exec() && query.next()) {
        return query.value(0);
    }
    
    return defaultValue;
}

// 获取最后的错误信息
QString SQLiteManager::getLastError() const
{
    return lastError;
}

// Helper function for query execution with error handling
bool SQLiteManager::executeQuery(QSqlQuery& query, const QString& errorContext) {
    if (!query.exec()) {
        lastError = QString("%1: %2").arg(errorContext).arg(query.lastError().text());
        qDebug() << lastError;
        return false;
    }
    return true;
}

// 插入字段值
bool SQLiteManager::insertField(const QString& tableName, const QString& fieldName, const QString& value, const QDateTime& timestamp) {
    QMutexLocker locker(&mutex);
    
    qDebug() << "insertField 被调用: 表名=[" << tableName 
             << "] 字段名=[" << fieldName 
             << "] 值=[" << value << "]";
    
    // 确保数据库连接已打开
    if (!ensureConnectionOpen(DBType::PlcData, false)) {
        lastError = "数据库未打开";
        qDebug() << "insertField 失败: 数据库未打开";
        return false;
    }
    
    // 确保表存在
    if (!tableExists(DBType::PlcData, tableName)) {
        qDebug() << "表 " << tableName << " 不存在，尝试创建...";
        if (!createTable(DBType::PlcData, tableName)) {
            lastError = QString("无法创建表 %1: %2").arg(tableName).arg(lastError);
            qDebug() << lastError;
            return false;
        }
    }
    
    bool success = false;
    
    // 开始事务
    databases[DBType::PlcData].transaction();
    
    try {
        QSqlQuery query(databases[DBType::PlcData]);
        QString sql = QString("INSERT INTO %1 (SN, %2, timestamp) VALUES (?, ?, ?)").arg(tableName).arg(fieldName);
        query.prepare(sql);
        
        // 绑定所有参数
        query.addBindValue(fieldName);
        query.addBindValue(value);
        query.addBindValue(timestamp);
        
        qDebug() << "执行SQL: " << sql;
        
        // 执行插入
        if (!query.exec()) {
            throw std::runtime_error(query.lastError().text().toStdString());
        }
        
        qDebug() << "SQL执行成功，受影响行数: " << query.numRowsAffected();
        
        // 提交事务
        if (!databases[DBType::PlcData].commit()) {
            throw std::runtime_error(databases[DBType::PlcData].lastError().text().toStdString());
        }
        
        success = true;
        qDebug() << "insertField 成功完成";
    }
    catch (const std::exception& e) {
        // 回滚事务
        databases[DBType::PlcData].rollback();
        lastError = QString("插入字段值失败: %1").arg(e.what());
        qDebug() << lastError;
    }
    
    return success;
}

// 更新字段值
bool SQLiteManager::updateFieldValue(const QString& tableName, const QString& fieldName,
                                    const QString& fieldValue, const QDateTime& timestamp)
{
    // 使用轻量级锁，避免UI阻塞
    QMutexLocker locker(&mutex);
    qDebug() << "标准更新函数: " << tableName << fieldName << fieldValue;
    
    try {
        // 确保数据库连接已打开
        if (!ensureConnectionOpen(DBType::PlcData, false)) {
            lastError = "数据库未打开";
            return false;
        }
        
        // 确保表存在
        if (!isTableExist(tableName)) {
            if (!createTable(tableName)) {
                return false;
            }
        }
        
        // 确保字段存在 - 特殊处理SN字段
        if (!isFieldExist(tableName, fieldName)) {
            if (!addField(tableName, fieldName)) {
                return false;
            }
        }
        
        QSqlQuery query(databases[DBType::PlcData]);
        
        // 尝试更新现有记录
        QString updateSql = QString("UPDATE '%1' SET '%2' = ? WHERE id = 1")
                         .arg(tableName).arg(fieldName);
        
        bool success = false;
        
        if (query.prepare(updateSql)) {
            query.bindValue(0, fieldValue);
            
            if (query.exec()) {
                if (query.numRowsAffected() > 0) {
                    success = true;
                }
            }
        }
        
        // 如果没有更新任何行，尝试插入新记录
        if (!success) {
            // 创建插入SQL
            QString insertSql;
            
            // 检查id字段是否存在
            if (!isFieldExist(tableName, "id")) {
                insertSql = QString("INSERT INTO '%1' ('%2', timestamp) VALUES (?, ?)")
                          .arg(tableName).arg(fieldName);
            } else {
                insertSql = QString("INSERT INTO '%1' (id, '%2', timestamp) VALUES (1, ?, ?)")
                          .arg(tableName).arg(fieldName);
            }
            
            if (query.prepare(insertSql)) {
                query.bindValue(0, fieldValue);
                query.bindValue(1, timestamp.toString(Qt::ISODate));
                
                success = query.exec();
                if (!success) {
                    lastError = query.lastError().text();
                }
            } else {
                lastError = query.lastError().text();
            }
        }
        
        return success;
    }
    catch (const std::exception& e) {
        lastError = QString("更新字段值失败: %1").arg(e.what());
        return false;
    }
    catch (...) {
        lastError = "更新字段值时发生未知异常";
        return false;
    }
}

// 插入表数据
bool SQLiteManager::insertTableData(const QString& tableName,  const QString& values,
                               const QDateTime& timestamp) {
    QMutexLocker locker(&mutex);
    
    qDebug() << "\n===== insertTableData 开始 =====";
    qDebug() << "insertTableData 被调用: 表名=[" << tableName 
             << "] 值=[" << values << "]";
    
    // 确保数据库连接已打开
    qDebug() << "检查数据库连接...";
    if (!ensureConnectionOpen(DBType::PlcData, false)) {
        lastError = "数据库未打开";
        qDebug() << "ERROR: 数据库未打开";
        return false;
    }
    qDebug() << "数据库连接已打开";
    
    // 检查values是否为空，如果为空则返回错误
    if (values.isEmpty()) {
        lastError = "数据值为空";
        qDebug() << "WARNING: 数据值为空，将使用默认值 '0'";
    }
    
    QString actualValue = values.isEmpty() ? "0" : values;
    qDebug() << "使用的数据值: " << actualValue;
    
    // 确保表存在
    qDebug() << "检查表是否存在: " << tableName;
    if (!tableExists(DBType::PlcData, tableName)) {
        qDebug() << "表 " << tableName << " 不存在，尝试创建...";
        if (!createTable(DBType::PlcData, tableName)) {
            lastError = QString("无法创建表 %1: %2").arg(tableName).arg(lastError);
            qDebug() << "ERROR: 创建表失败: " << lastError;
            return false;
        }
        qDebug() << "表创建成功: " << tableName;
    } else {
        qDebug() << "表已存在: " << tableName;
    }
    
    bool success = false;
    
    // 开始事务
    qDebug() << "开始数据库事务...";
    if (!databases[DBType::PlcData].transaction()) {
        lastError = "无法开始事务: " + databases[DBType::PlcData].lastError().text();
        qDebug() << "ERROR: " << lastError;
        return false;
    }
    qDebug() << "事务开始成功";
    
    try {
        QSqlQuery query(databases[DBType::PlcData]);
        
        // 步骤1: 获取表结构
        QString checkColumnSql = QString("PRAGMA table_info('%1')").arg(tableName);
        qDebug() << "执行SQL: " << checkColumnSql;
        
        if (!query.exec(checkColumnSql)) {
            QString error = "检查表结构失败: " + query.lastError().text();
            qDebug() << "ERROR: " << error;
            throw std::runtime_error(error.toStdString());
        }
        
        // 获取表中的列名
        QStringList columnNames;
        while (query.next()) {
            QString colName = query.value(1).toString();
            columnNames.append(colName);
        }
        
        qDebug() << "表结构列名: " << columnNames.join(", ");
        
        // 步骤2: 检查是否存在value字段，如果不存在则添加
        if (!columnNames.contains("value", Qt::CaseInsensitive)) {
            QString addColumnSql = QString("ALTER TABLE '%1' ADD COLUMN 'value' TEXT").arg(tableName);
            qDebug() << "执行SQL: " << addColumnSql;
            
            if (!query.exec(addColumnSql)) {
                QString error = "添加value字段失败: " + query.lastError().text();
                qDebug() << "ERROR: " << error;
                throw std::runtime_error(error.toStdString());
            }
            
            qDebug() << "成功添加value字段";
        }
        
        // 步骤3: 插入数据
        QString insertSql = QString("INSERT INTO '%1' (value, timestamp) VALUES (?, ?)").arg(tableName);
        qDebug() << "执行SQL: " << insertSql;
        qDebug() << "  参数1: " << actualValue;
        qDebug() << "  参数2: " << timestamp.toString(Qt::ISODate);
        
        if (!query.prepare(insertSql)) {
            QString error = "SQL准备失败: " + query.lastError().text();
            qDebug() << "ERROR: " << error;
            throw std::runtime_error(error.toStdString());
        }
        
        query.bindValue(0, actualValue);
        query.bindValue(1, timestamp);
        
        // 执行插入
        if (!query.exec()) {
            QString error = "执行SQL失败: " + query.lastError().text();
            qDebug() << "ERROR: " << error;
            throw std::runtime_error(error.toStdString());
        }
        
        int affectedRows = query.numRowsAffected();
        qDebug() << "SQL执行成功，影响行数: " << affectedRows;
        
        // 提交事务
        qDebug() << "提交事务...";
        if (!databases[DBType::PlcData].commit()) {
            QString error = "提交事务失败: " + databases[DBType::PlcData].lastError().text();
            qDebug() << "ERROR: " << error;
            throw std::runtime_error(error.toStdString());
        }
        
        success = true;
        qDebug() << "insertTableData 成功完成事务提交";
    }
    catch (const std::exception& e) {
        // 回滚事务
        qDebug() << "发生异常，回滚事务";
        databases[DBType::PlcData].rollback();
        lastError = QString("插入表数据失败: %1").arg(e.what());
        qDebug() << "ERROR: " << lastError;
        LogHandler::getInstance(nullptr)->error(lastError);
    }
    
    qDebug() << "===== insertTableData 结束，结果: " << (success ? "成功" : "失败") << " =====\n";
    return success;
}

// 更新系统属性
bool SQLiteManager::updateProperty(const QString& propertyName, const QString& propertyValue, 
                              const QDateTime& timestamp) {
    QMutexLocker locker(&mutex);
    
    // 确保数据库连接已打开
    if (!ensureConnectionOpen(DBType::System, false)) {
        lastError = "数据库未打开";
        return false;
    }
    
    bool success = false;
    
    // 开始事务
    databases[DBType::System].transaction();
    
    try {
        QSqlQuery query(databases[DBType::System]);
        
        // 首先检查是否存在该属性记录
        QString checkSql = "SELECT COUNT(*) FROM properties WHERE name = ?";
        query.prepare(checkSql);
        query.addBindValue(propertyName);
        
        if (!query.exec() || !query.next()) {
            throw std::runtime_error(query.lastError().text().toStdString());
        }
        
        int count = query.value(0).toInt();
        QString sql;
        
        if (count > 0) {
            // 更新已有记录
            sql = "UPDATE properties SET value = ?, timestamp = ? WHERE name = ?";
            query.prepare(sql);
            query.addBindValue(propertyValue);
            query.addBindValue(timestamp);
            query.addBindValue(propertyName);
        } else {
            // 插入新记录
            sql = "INSERT INTO properties (name, value, timestamp) VALUES (?, ?, ?)";
            query.prepare(sql);
            query.addBindValue(propertyName);
            query.addBindValue(propertyValue);
            query.addBindValue(timestamp);
        }
        
        // 执行更新或插入
        if (!query.exec()) {
            throw std::runtime_error(query.lastError().text().toStdString());
        }
        
        // 提交事务
        if (!databases[DBType::System].commit()) {
            throw std::runtime_error(databases[DBType::System].lastError().text().toStdString());
        }
        
        success = true;
    }
    catch (const std::exception& e) {
        // 回滚事务
        databases[DBType::System].rollback();
        lastError = QString("更新系统属性失败: %1").arg(e.what());
        qDebug() << lastError;
    }
    
    return success;
}

// 插入报警信息
bool SQLiteManager::insertAlarm(const QString& alarmType, const QString& location, 
                           const QString& value, const QString& level,
                           const QDateTime& timestamp) {
    QMutexLocker locker(&mutex);
    
    // 确保数据库连接已打开
    if (!ensureConnectionOpen(DBType::PlcData, false)) {
        lastError = "数据库未打开";
        return false;
    }
    
    bool success = false;
    
    // 开始事务
    databases[DBType::PlcData].transaction();
    
    try {
        QSqlQuery query(databases[DBType::PlcData]);
        QString sql = "INSERT INTO alarms (timestamp, type, location, value, level, acknowledged) VALUES (?, ?, ?, ?, ?, ?)";
        query.prepare(sql);
        
        // 绑定参数
        query.addBindValue(timestamp);
        query.addBindValue(alarmType);
        query.addBindValue(location);
        query.addBindValue(value);
        query.addBindValue(level);
        query.addBindValue(false); // 默认未确认
        
        // 执行插入
        if (!query.exec()) {
            throw std::runtime_error(query.lastError().text().toStdString());
        }
        
        // 提交事务
        if (!databases[DBType::PlcData].commit()) {
            throw std::runtime_error(databases[DBType::PlcData].lastError().text().toStdString());
        }
        
        success = true;
    }
    catch (const std::exception& e) {
        // 回滚事务
        databases[DBType::PlcData].rollback();
        lastError = QString("插入报警信息失败: %1").arg(e.what());
        qDebug() << lastError;
    }
    
    return success;
}

// 保存系统参数
bool SQLiteManager::saveSystemParams(const QVariantMap& params) {
    QMutexLocker locker(&mutex);
    
    // 确保数据库连接已打开
    if (!ensureConnectionOpen(DBType::System, false)) {
        return false;
    }
    
    bool success = true;
    
    try {
        QDateTime now = QDateTime::currentDateTime();
        
        // 遍历参数Map
        QMapIterator<QString, QVariant> i(params);
        while (i.hasNext()) {
            i.next();
            
            // 使用单独的事务和查询对象处理每个参数
            QSqlQuery query(databases[DBType::System]);
            
            // 开始单个事务
            if (!databases[DBType::System].transaction()) {
                lastError = "无法开始事务: " + databases[DBType::System].lastError().text();
                qDebug() << lastError;
                return false;
            }
            
            // 先检查表是否存在
            if (!tableExists(DBType::System, "properties")) {
                // 创建表
                if (!createRequiredTables(DBType::System)) {
                    databases[DBType::System].rollback();
                    return false;
                }
            }
            
            // 准备SQL语句
            QString sql = "INSERT OR REPLACE INTO properties (name, value, timestamp) VALUES (?, ?, ?)";
            if (!query.prepare(sql)) {
                lastError = QString("准备SQL语句失败: %1").arg(query.lastError().text());
                qDebug() << lastError;
                databases[DBType::System].rollback();
                return false;
            }
            
            // 绑定参数
            query.bindValue(0, i.key());
            query.bindValue(1, i.value().toString());
            query.bindValue(2, now);
            
            // 执行插入
            if (!query.exec()) {
                lastError = QString("执行SQL失败: %1 (SQL: %2)").arg(query.lastError().text()).arg(sql);
                qDebug() << lastError;
                databases[DBType::System].rollback();
                return false;
            }
            
            // 提交事务
            if (!databases[DBType::System].commit()) {
                lastError = QString("提交事务失败: %1").arg(databases[DBType::System].lastError().text());
                qDebug() << lastError;
                databases[DBType::System].rollback();
                return false;
            }
        }
    }
    catch (const std::exception& e) {
        lastError = QString("保存系统参数失败: %1").arg(e.what());
        qDebug() << lastError;
        success = false;
    }
    
    return success;
}

// 加载系统参数
QVariantMap SQLiteManager::loadSystemParams() {
    QMutexLocker locker(&mutex);
    QVariantMap result;
    
    // 确保数据库连接已打开
    if (!ensureConnectionOpen(DBType::System, false)) {
        lastError = "数据库未打开";
        return result;
    }
    
    try {
        QSqlQuery query(databases[DBType::System]);
        QString sql = "SELECT name, value FROM properties";
        
        if (!query.exec(sql)) {
            throw std::runtime_error(query.lastError().text().toStdString());
        }
        
        while (query.next()) {
            QString name = query.value(0).toString();
            QString value = query.value(1).toString();
            result[name] = value;
        }
    }
    catch (const std::exception& e) {
        lastError = QString("加载系统参数失败: %1").arg(e.what());
        qDebug() << lastError;
    }
    
    return result;
}

// 检查字段是否存在
bool SQLiteManager::isFieldExist(const QString& tableName, const QString& fieldName)
{
    if (!ensureConnectionOpen(DBType::PlcData, true)) {
        return false;
    }
    
    QSqlDatabase& db = databases[DBType::PlcData];
    QSqlQuery query(db);
    
    // 使用SQLite的PRAGMA table_info查询表的字段信息
    query.prepare(QString("PRAGMA table_info(%1)").arg(tableName));
    
    if (!query.exec()) {
        lastError = QString("检查字段存在时发生错误: %1").arg(query.lastError().text());
        return false;
    }
    
    // 遍历结果，检查字段是否存在
    while (query.next()) {
        if (query.value("name").toString().toLower() == fieldName.toLower()) {
            return true;
        }
    }
    
    return false;
}

// 添加字段
bool SQLiteManager::addField(const QString& tableName, const QString& fieldName)
{
    if (!ensureConnectionOpen(DBType::PlcData, true)) {
        return false;
    }
    
    // 如果字段已存在，直接返回成功
    if (isFieldExist(tableName, fieldName)) {
        return true;
    }
    
    QSqlDatabase& db = databases[DBType::PlcData];
    QSqlQuery query(db);
    
    // 添加字段的SQL
    QString sql = QString("ALTER TABLE %1 ADD COLUMN %2 TEXT").arg(tableName).arg(fieldName);
    
    if (!query.exec(sql)) {
        lastError = QString("添加字段错误: %1").arg(query.lastError().text());
        return false;
    }
    
    return true;
}

// 创建表 (PlcData数据库简化版本)
bool SQLiteManager::createTable(const QString& tableName)
{
    // 默认在PlcData数据库中创建表
    return createTable(DBType::PlcData, tableName);
}

// 通过SN值更新特定字段
bool SQLiteManager::updateFieldValue(const QString& tableName, const QString& snValue, const QString& fieldName, const QString& fieldValue, const QDateTime& timestamp)
{
    // 使用轻量级锁，避免UI阻塞
    QMutexLocker locker(&mutex);
    qDebug() << "SN更新函数: " << tableName << snValue << fieldName << fieldValue;
    
    try {
        // 确保数据库连接已打开
        if (!ensureConnectionOpen(DBType::PlcData, false)) {
            return false;
        }
        
        // 确保表存在
        if (!isTableExist(tableName)) {
            if (!createTable(tableName)) {
                return false;
            }
        }
        
        // 确保字段存在
        if (!isFieldExist(tableName, fieldName)) {
            if (!addField(tableName, fieldName)) {
                return false;
            }
        }
        
        // 确保SN字段存在
        if (!isFieldExist(tableName, "SN")) {
            if (!addField(tableName, "SN")) {
                return false;
            }
        }
        
        QSqlQuery query(databases[DBType::PlcData]);
        
        // 查询是否存在指定SN值的记录
        query.prepare(QString("SELECT rowid FROM '%1' WHERE SN = ?").arg(tableName));
        query.addBindValue(snValue);
        
        bool hasRecord = false;
        int rowId = -1;
        
        if (query.exec() && query.next()) {
            hasRecord = true;
            rowId = query.value(0).toInt();
        }
        
        // 根据是否存在记录决定执行UPDATE还是INSERT
        if (hasRecord) {
            // 存在记录，更新字段值
            query.prepare(QString("UPDATE '%1' SET '%2' = ?, timestamp = ? WHERE rowid = ?")
                        .arg(tableName)
                        .arg(fieldName));
            query.addBindValue(fieldValue);
            query.addBindValue(timestamp.toString(Qt::ISODate));
            query.addBindValue(rowId);
        } else {
            // 不存在记录，插入新记录
            query.prepare(QString("INSERT INTO '%1' (SN, '%2', timestamp) VALUES (?, ?, ?)")
                        .arg(tableName)
                        .arg(fieldName));
            query.addBindValue(snValue);
            query.addBindValue(fieldValue);
            query.addBindValue(timestamp.toString(Qt::ISODate));
        }
        
        // 执行SQL
        if (!query.exec()) {
            lastError = query.lastError().text();
            return false;
        }
        
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("更新字段值失败: %1").arg(e.what());
        return false;
    }
    catch (...) {
        lastError = "更新字段值时发生未知异常";
        return false;
    }
}
