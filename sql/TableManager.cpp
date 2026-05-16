#include "TableManager.h"
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>

// 构造函数
TableManager::TableManager(QObject* parent)
    : QObject(parent)
{
    connectionFactory = SQLiteConnectionFactory::getInstance();
    
    // 初始化表创建标志
    for (int i = 0; i < 3; i++) {
        tablesInitialized[static_cast<DBType>(i)] = false;
    }
}

// 析构函数
TableManager::~TableManager()
{
}

// 检查表是否存在
bool TableManager::tableExists(DBType dbType, const QString& tableName)
{
    QMutexLocker locker(&mutex);
    qDebug() << "检查表是否存在: " << tableName << " 数据库类型:" << static_cast<int>(dbType);
    
    try {
        // 获取数据库连接
        qDebug() << "tableExists: 获取数据库连接...";
        QSqlDatabase db = connectionFactory->getConnection(dbType);
        
        if (!db.isValid()) {
            lastError = "数据库连接无效";
            qDebug() << lastError;
            return false;
        }
        
        if (!db.isOpen()) {
            lastError = "数据库连接未打开";
            qDebug() << lastError;
            return false;
        }
        
        qDebug() << "tableExists: 准备执行查询...";
        QSqlQuery query(db);
        query.setForwardOnly(true); // 减少内存使用
        
        // 使用参数化查询
        if (!query.prepare("SELECT name FROM sqlite_master WHERE type='table' AND name=?")) {
            lastError = QString("查询准备失败: %1").arg(query.lastError().text());
            qDebug() << lastError;
            return false;
        }
        
        qDebug() << "tableExists: 绑定参数:" << tableName;
        query.addBindValue(tableName);
        
        qDebug() << "tableExists: 执行查询...";
        if (!query.exec()) {
            lastError = QString("查询失败: %1").arg(query.lastError().text());
            qDebug() << lastError;
            return false;
        }
        
        bool exists = query.next();
        qDebug() << "tableExists: 表 " << tableName << (exists ? " 存在" : " 不存在");
        return exists;
    }
    catch (const std::exception& e) {
        lastError = QString("检查表是否存在时发生异常: %1").arg(e.what());
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
    catch (...) {
        lastError = "检查表是否存在时发生未知异常";
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
}

// 创建表
bool TableManager::createTable(DBType dbType, const QString& tableName, 
                             const QVector<ColumnDef>& columns,
                             const QStringList& primaryKeys)
{
    QMutexLocker locker(&mutex);
    qDebug() << "开始创建表: " << tableName << " 数据库类型:" << static_cast<int>(dbType);
    
    try {
        if (columns.isEmpty()) {
            lastError = tr("创建表 %1 失败: 未提供列定义").arg(tableName);
            qDebug() << lastError;
            return false;
        }
        
        // 获取数据库连接
        QSqlDatabase db = connectionFactory->getConnection(dbType);
        if (!db.isValid() || !db.isOpen()) {
            lastError = "数据库连接无效或未打开";
            qDebug() << lastError;
            return false;
        }
        
        QString sql = QString("CREATE TABLE IF NOT EXISTS %1 (").arg(tableName);
        
        QStringList columnDefs;
        QStringList normalPrimaryKeys;
        
        // 处理列定义
        for (const auto& column : columns) {
            QString columnDef = QString("%1 %2").arg(column.name).arg(column.type);
            
            if (column.isPrimaryKey && primaryKeys.isEmpty()) {
                columnDef += " PRIMARY KEY";
            }
            
            if (column.isNotNull) {
                columnDef += " NOT NULL";
            }
            
            if (column.isUnique) {
                columnDef += " UNIQUE";
            }
            
            if (!column.defaultValue.isEmpty()) {
                columnDef += QString(" DEFAULT %1").arg(column.defaultValue);
            }
            
            columnDefs.append(columnDef);
            
            // 对于需要在最后定义的复合主键，先收集列名
            if (column.isPrimaryKey && !primaryKeys.isEmpty()) {
                normalPrimaryKeys.append(column.name);
            }
        }
        
        // 处理复合主键
        if (!primaryKeys.isEmpty()) {
            QString pkDef = QString("PRIMARY KEY (%1)").arg(primaryKeys.join(", "));
            columnDefs.append(pkDef);
        } else if (!normalPrimaryKeys.isEmpty()) {
            QString pkDef = QString("PRIMARY KEY (%1)").arg(normalPrimaryKeys.join(", "));
            columnDefs.append(pkDef);
        }
        
        sql += columnDefs.join(", ");
        sql += ")";
        
        qDebug() << "SQL语句:" << sql;
        
        return execQuery(db, sql);
    }
    catch (const std::exception& e) {
        lastError = QString("创建表异常: %1").arg(e.what());
        qDebug() << lastError;
        return false;
    }
    catch (...) {
        lastError = "创建表时发生未知异常";
        qDebug() << lastError;
        return false;
    }
}

// 创建复合主键表
bool TableManager::createTableWithCompositePK(DBType dbType, const QString& tableName, 
                                            const QVector<ColumnDef>& columns, 
                                            const QStringList& primaryKeys)
{
    return createTable(dbType, tableName, columns, primaryKeys);
}

// 执行SQL语句
bool TableManager::execQuery(QSqlDatabase& db, const QString& sql)
{
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        lastError = QString("SQL执行失败: %1").arg(query.lastError().text());
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
    return true;
}

// 创建所需的表
bool TableManager::createRequiredTables(DBType dbType)
{
    QMutexLocker locker(&mutex);
    
    // 检查是否已经初始化过
    if (tablesInitialized[dbType]) {
        qDebug() << "表已经初始化过，跳过创建: " << static_cast<int>(dbType);
        return true;
    }
    
    qDebug() << "开始创建必要的表，数据库类型:" << static_cast<int>(dbType);
    
    try {
        // 获取数据库连接
        qDebug() << "createRequiredTables: 获取数据库连接... 类型:" << static_cast<int>(dbType);
        QSqlDatabase db = connectionFactory->getConnection(dbType);
        
        // 分步检查连接状态
        if (!db.isValid()) {
            lastError = "数据库连接无效";
            qDebug() << lastError;
            emit error(lastError);
            return false;
        }
        
        if (!db.isOpen()) {
            lastError = "数据库连接未打开";
            qDebug() << lastError;
            
            // 尝试重新打开连接
            qDebug() << "尝试重新打开数据库连接...";
            if (!connectionFactory->createConnection(dbType)) {
                lastError = "无法重新打开数据库连接: " + connectionFactory->getLastError();
                qDebug() << lastError;
                emit error(lastError);
                return false;
            }
            
            // 重新获取连接
            db = connectionFactory->getConnection(dbType);
            if (!db.isOpen()) {
                lastError = "重新获取的数据库连接仍未打开";
                qDebug() << lastError;
                emit error(lastError);
                return false;
            }
            
            qDebug() << "成功重新打开数据库连接";
        }
        
        bool result = false;
        
        // 根据数据库类型创建不同的表
        qDebug() << "createRequiredTables: 根据类型创建表... 类型:" << static_cast<int>(dbType);
        switch (dbType) {
            case DBType::System:
                result = createSystemTables(db);
                break;
                
            case DBType::PlcData:
                result = createPlcDataTables(db);
                break;
                
            case DBType::Parameters:
                result = createParametersTables(db);
                break;
                
            default:
                lastError = "未知的数据库类型";
                qDebug() << lastError;
                emit error(lastError);
                return false;
        }
        
        // 如果成功创建表，标记为已初始化
        if (result) {
            tablesInitialized[dbType] = true;
            qDebug() << "表创建成功，数据库类型:" << static_cast<int>(dbType);
        } else {
            qDebug() << "表创建失败，数据库类型:" << static_cast<int>(dbType);
        }
        
        return result;
    }
    catch (const std::exception& e) {
        lastError = QString("创建表异常: %1").arg(e.what());
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
    catch (...) {
        lastError = "创建表时发生未知异常";
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
}

// 创建系统表
bool TableManager::createSystemTables(QSqlDatabase& db)
{
    qDebug() << "创建系统数据库表";
    
    // 创建properties表
    if (!tableExists(DBType::System, "properties")) {
        qDebug() << "properties表不存在，开始创建...";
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
        
        if (!createTable(DBType::System, "properties", propertiesColumns)) {
            lastError = "创建properties表失败: " + lastError;
            qDebug() << lastError;
            return false;
        }
        qDebug() << "properties表创建成功";
    }
    
    return true;
}

// 创建PLC数据表
bool TableManager::createPlcDataTables(QSqlDatabase& db)
{
    qDebug() << "创建PLC数据库表";
    bool result = true;
    
    // 创建field_values表
    if (!tableExists(DBType::PlcData, "field_values")) {
        qDebug() << "field_values表不存在，开始创建...";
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
        
        if (!createTable(DBType::PlcData, "field_values", fieldValuesColumns)) {
            lastError = "创建field_values表失败: " + lastError;
            qDebug() << lastError;
            return false;
        }
        qDebug() << "field_values表创建成功";
    }
    
    // 创建field_properties表
    if (!tableExists(DBType::PlcData, "field_properties")) {
        qDebug() << "field_properties表不存在，开始创建...";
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
        
        QStringList fieldPropertiesPK = {"table_name", "field_name", "property_name"};
        
        if (!createTableWithCompositePK(DBType::PlcData, "field_properties", fieldPropertiesColumns, fieldPropertiesPK)) {
            lastError = "创建field_properties表失败: " + lastError;
            qDebug() << lastError;
            return false;
        }
        qDebug() << "field_properties表创建成功";
    }
    
    // 创建alarms表
    if (!tableExists(DBType::PlcData, "alarms")) {
        qDebug() << "alarms表不存在，开始创建...";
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
        
        if (!createTable(DBType::PlcData, "alarms", alarmsColumns)) {
            lastError = "创建alarms表失败: " + lastError;
            qDebug() << lastError;
            return false;
        }
        qDebug() << "alarms表创建成功";
    }
    
    return result;
}

// 创建参数表
bool TableManager::createParametersTables(QSqlDatabase& db)
{
    qDebug() << "创建参数数据库表";
    
    // 创建parameters表
    if (!tableExists(DBType::Parameters, "parameters")) {
        qDebug() << "parameters表不存在，开始创建...";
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
        valueCol.type = "TEXT";
        
        ColumnDef defaultValueCol;
        defaultValueCol.name = "default_value";
        defaultValueCol.type = "TEXT";
        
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
        updateTimeCol.type = "TEXT DEFAULT CURRENT_TIMESTAMP";
        
        parametersColumns.append(idCol);
        parametersColumns.append(nameCol);
        parametersColumns.append(categoryCol);
        parametersColumns.append(valueCol);
        parametersColumns.append(defaultValueCol);
        parametersColumns.append(unitCol);
        parametersColumns.append(descriptionCol);
        parametersColumns.append(readOnlyCol);
        parametersColumns.append(updateTimeCol);
        
        if (!createTable(DBType::Parameters, "parameters", parametersColumns)) {
            lastError = "创建parameters表失败: " + lastError;
            qDebug() << lastError;
            return false;
        }
        qDebug() << "parameters表创建成功";
    }
    
    return true;
}

// 重置初始化状态
void TableManager::resetInitializationState(DBType dbType)
{
    QMutexLocker locker(&mutex);
    tablesInitialized[dbType] = false;
}

// 获取最后的错误
QString TableManager::getLastError() const
{
    return lastError;
} 