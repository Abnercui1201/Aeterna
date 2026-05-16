#include "BaseView.h"
#include "BaseModel.h"
#include "BaseController.h"

BaseView::BaseView(QWidget* parent)
    : QWidget(parent), m_model(nullptr), m_controller(nullptr), m_autoUpdateEnabled(false)
{
    m_autoUpdateTimer = new QTimer(this);
    connect(m_autoUpdateTimer, &QTimer::timeout, this, &BaseView::onAutoUpdateTimer);
}

BaseView::~BaseView()
{
}

void BaseView::setModel(BaseModel* model)
{
    if (m_model == model) return;
    
    if (m_model) {
        disconnect(m_model, &BaseModel::dataChanged, this, &BaseView::onModelDataChanged);
    }
    
    m_model = model;
    
    if (m_model) {
        connect(m_model, &BaseModel::dataChanged, this, &BaseView::onModelDataChanged);
        updateView();
    }
}

void BaseView::setController(BaseController* controller)
{
    m_controller = controller;
}

void BaseView::bindData(const QString& key, QWidget* widget, const QString& property)
{
    m_dataBindings[key] = qMakePair(widget, property);
    if (m_model) {
        updateView(key);
    }
}

void BaseView::unbindData(const QString& key)
{
    m_dataBindings.remove(key);
}

void BaseView::updateView(const QString& key)
{
    if (!m_model) return;
    
    if (key.isEmpty()) {
        for (auto it = m_dataBindings.begin(); it != m_dataBindings.end(); ++it) {
            updateBoundWidget(it.key(), m_model->getData(it.key()));
        }
    } else if (m_dataBindings.contains(key)) {
        updateBoundWidget(key, m_model->getData(key));
    }
}

void BaseView::enableAutoUpdate(int interval)
{
    if (interval > 0) {
        m_autoUpdateEnabled = true;
        m_autoUpdateTimer->start(interval);
    } else {
        disableAutoUpdate();
    }
}

void BaseView::disableAutoUpdate()
{
    m_autoUpdateEnabled = false;
    m_autoUpdateTimer->stop();
}

void BaseView::showMessage(const QString& message, const QString& type)
{
    Q_UNUSED(message); Q_UNUSED(type);
}

void BaseView::showLoading(bool loading, const QString& message)
{
    Q_UNUSED(loading); Q_UNUSED(message);
}

void BaseView::onDataChanged(const QString& key, const QVariant& value)
{
    Q_UNUSED(key); Q_UNUSED(value);
}

void BaseView::onViewShown()
{
}

void BaseView::onViewHidden()
{
}

void BaseView::onViewClosed()
{
}

void BaseView::handleUserAction(const QString& action, const QVariant& data)
{
    emit userAction(action, data);
    if (m_controller) {
        m_controller->handleAction(action, data);
    }
}

void BaseView::handleViewEvent(const QString& event, const QVariant& data)
{
    emit viewEvent(event, data);
}

void BaseView::onModelDataChanged(const QString& key, const QVariant& oldValue, const QVariant& newValue)
{
    Q_UNUSED(oldValue);
    updateView(key);
    onDataChanged(key, newValue);
}

void BaseView::onAutoUpdateTimer()
{
    updateView();
}

void BaseView::updateBoundWidget(const QString& key, const QVariant& value)
{
    if (m_dataBindings.contains(key)) {
        auto binding = m_dataBindings[key];
        binding.first->setProperty(binding.second.toLatin1().constData(), value);
    }
}
