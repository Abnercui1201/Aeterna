#include "BaseController.h"
#include "BaseModel.h"
#include "BaseView.h"
#include <QDebug>

BaseController::BaseController(QObject* parent)
    : QObject(parent), m_model(nullptr), m_view(nullptr), m_nextTimerId(1), m_initialized(false), m_running(false)
{
}

BaseController::~BaseController()
{
    stop();
    for (auto timer : m_timers) {
        timer->stop();
        delete timer;
    }
}

void BaseController::setModel(BaseModel* model)
{
    m_model = model;
}

void BaseController::setView(BaseView* view)
{
    m_view = view;
}

bool BaseController::init()
{
    if (m_initialized) return true;
    initBusinessLogic();
    m_initialized = true;
    return true;
}

void BaseController::start()
{
    if (m_running) return;
    m_running = true;
}

void BaseController::stop()
{
    if (!m_running) return;
    m_running = false;
}

bool BaseController::handleAction(const QString& action, const QVariant& data)
{
    if (!validateAction(action, data)) return false;
    QVariant result = processBusinessLogic(action, data);
    logAction(action, data, result);
    emit actionCompleted(action, true, result);
    return true;
}

QVariant BaseController::processBusinessLogic(const QString& operation, const QVariant& data)
{
    Q_UNUSED(operation);
    Q_UNUSED(data);
    return QVariant();
}

bool BaseController::validateAction(const QString& action, const QVariant& data)
{
    Q_UNUSED(action);
    Q_UNUSED(data);
    return true;
}

void BaseController::logAction(const QString& action, const QVariant& data, const QVariant& result)
{
    Q_UNUSED(action);
    Q_UNUSED(data);
    Q_UNUSED(result);
}

void BaseController::onModelDataChanged(const QString& key, const QVariant& oldValue, const QVariant& newValue)
{
    Q_UNUSED(key);
    Q_UNUSED(oldValue);
    Q_UNUSED(newValue);
}

void BaseController::onViewEvent(const QString& event, const QVariant& data)
{
    Q_UNUSED(event);
    Q_UNUSED(data);
}

void BaseController::onTimerTimeout(int timerId)
{
    if (m_timerTasks.contains(timerId)) {
        m_timerTasks[timerId]();
    }
}

int BaseController::setTimer(int interval, std::function<void()> task)
{
    int id = m_nextTimerId++;
    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, [this, id]() { onTimerTimeout(id); });
    timer->start(interval);
    m_timers[id] = timer;
    m_timerTasks[id] = task;
    return id;
}

void BaseController::clearTimer(int timerId)
{
    if (m_timers.contains(timerId)) {
        m_timers[timerId]->stop();
        delete m_timers.take(timerId);
        m_timerTasks.remove(timerId);
    }
}

int BaseController::setSingleShotTimer(int delay, std::function<void()> task)
{
    int id = m_nextTimerId++;
    QTimer::singleShot(delay, [this, id, task]() {
        task();
    });
    return id;
}
