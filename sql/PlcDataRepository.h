#ifndef PLCDATA_REPOSITORY_H
#define PLCDATA_REPOSITORY_H

#include <QObject>
#include "DatabaseManager.h"

/**
 * @brief PLC数据仓储
 * 
 * 负责PLC字段和属性的持久化操作
 */
class PlcDataRepository : public QObject {
    Q_OBJECT
    
public:
    explicit PlcDataRepository(IDatabaseManager* dbManager, QObject* parent = nullptr) 
        : QObject(parent), m_dbManager(dbManager) {}
    
private:
    IDatabaseManager* m_dbManager;
};

#endif // PLCDATA_REPOSITORY_H
