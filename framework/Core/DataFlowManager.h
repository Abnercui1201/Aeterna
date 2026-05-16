#ifndef DATA_FLOW_MANAGER_H
#define DATA_FLOW_MANAGER_H

#include <QObject>

/**
 * @brief 数据流管理器
 * 
 * 负责管理系统内部数据流转
 */
class DataFlowManager : public QObject {
    Q_OBJECT
    
public:
    explicit DataFlowManager(QObject* parent = nullptr) : QObject(parent) {}
    
    bool init() { return true; }
    void stop() {}
};

#endif // DATA_FLOW_MANAGER_H
