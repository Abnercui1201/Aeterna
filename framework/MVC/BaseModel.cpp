#include "BaseModel.h"

BaseModel::BaseModel(QObject* parent)
    : QObject(parent), m_autoSaveEnabled(false)
{
    m_autoSaveTimer = new QTimer(this);
    connect(m_autoSaveTimer, &QTimer::timeout, this, &BaseModel::onAutoSaveTimer);
}

BaseModel::~BaseModel()
{
}

bool BaseModel::setData(const QString& key, const QVariant& value, bool notify)
{
    QMutexLocker locker(&m_dataMutex);
    QVariant oldValue = m_data.value(key);
    
    if (!beforeDataChange(key, oldValue, value)) return false;
    
    auto validation = validateData(key, value);
    if (!validation.first) {
        emit dataValidationFailed(key, value, validation.second);
        return false;
    }
    
    m_data[key] = value;
    afterDataChange(key, oldValue, value);
    
    if (notify) {
        emit dataChanged(key, oldValue, value);
    }
    return true;
}

QVariant BaseModel::getData(const QString& key, const QVariant& defaultValue) const
{
    QMutexLocker locker(&m_dataMutex);
    return m_data.value(key, defaultValue);
}

bool BaseModel::hasData(const QString& key) const
{
    QMutexLocker locker(&m_dataMutex);
    return m_data.contains(key);
}

bool BaseModel::removeData(const QString& key)
{
    QMutexLocker locker(&m_dataMutex);
    return m_data.remove(key) > 0;
}

QMap<QString, QVariant> BaseModel::getAllData() const
{
    QMutexLocker locker(&m_dataMutex);
    return m_data;
}

bool BaseModel::setDataBatch(const QMap<QString, QVariant>& data, bool notify)
{
    QMutexLocker locker(&m_dataMutex);
    for (auto it = data.begin(); it != data.end(); ++it) {
        m_data[it.key()] = it.value();
    }
    if (notify) {
        emit dataBatchChanged(data);
    }
    return true;
}

void BaseModel::clearData(bool notify)
{
    QMutexLocker locker(&m_dataMutex);
    m_data.clear();
    if (notify) {
        emit dataBatchChanged(QMap<QString, QVariant>());
    }
}

void BaseModel::enableAutoSave(int interval)
{
    if (interval > 0) {
        m_autoSaveEnabled = true;
        m_autoSaveTimer->start(interval);
    } else {
        disableAutoSave();
    }
}

void BaseModel::disableAutoSave()
{
    m_autoSaveEnabled = false;
    m_autoSaveTimer->stop();
}

bool BaseModel::saveData()
{
    return true;
}

bool BaseModel::loadData()
{
    return true;
}

std::pair<bool, QString> BaseModel::validateData(const QString& key, const QVariant& value)
{
    if (m_validators.contains(key)) {
        if (!m_validators[key](value)) {
            return {false, "Validation failed"};
        }
    }
    return {true, ""};
}

bool BaseModel::beforeDataChange(const QString& key, const QVariant& oldValue, const QVariant& newValue)
{
    Q_UNUSED(key); Q_UNUSED(oldValue); Q_UNUSED(newValue);
    return true;
}

void BaseModel::afterDataChange(const QString& key, const QVariant& oldValue, const QVariant& newValue)
{
    Q_UNUSED(key); Q_UNUSED(oldValue); Q_UNUSED(newValue);
}

void BaseModel::onAutoSaveTimer()
{
    saveData();
}
