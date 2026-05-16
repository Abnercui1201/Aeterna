#include "StepSequenceManager.h"
#include "ServiceBus.h"
#include "shared/IMotionEngine.h"
#include <QDebug>

StepSequenceManager::StepSequenceManager(QObject* parent)
    : QObject(parent), m_currentIndex(-1), m_running(false), m_paused(false)
{
    m_checkTimer = new QTimer(this);
    connect(m_checkTimer, &QTimer::timeout, this, &StepSequenceManager::checkCompletion);
}

void StepSequenceManager::setSteps(const QList<StepAction>& steps)
{
    m_steps = steps;
    m_currentIndex = -1;
}

void StepSequenceManager::addStep(const StepAction& step)
{
    m_steps.append(step);
}

void StepSequenceManager::clearSteps()
{
    m_steps.clear();
    m_currentIndex = -1;
}

void StepSequenceManager::start()
{
    if (m_steps.isEmpty()) return;
    
    m_running = true;
    m_paused = false;
    
    if (m_currentIndex < 0) {
        m_currentIndex = 0;
    }
    
    processNext();
}

void StepSequenceManager::pause()
{
    m_paused = true;
    m_checkTimer->stop();
    emit statusChanged("Paused");
}

void StepSequenceManager::stop()
{
    m_running = false;
    m_paused = false;
    m_checkTimer->stop();
    m_currentIndex = -1;
    emit statusChanged("Stopped");
}

void StepSequenceManager::stepForward()
{
    if (m_currentIndex < 0) m_currentIndex = 0;
    else m_currentIndex++;
    
    if (m_currentIndex < m_steps.size()) {
        processNext();
    } else {
        stop();
        emit sequenceFinished();
    }
}

void StepSequenceManager::processNext()
{
    if (!m_running || m_paused || m_currentIndex >= m_steps.size()) {
        if (m_currentIndex >= m_steps.size()) {
            stop();
            emit sequenceFinished();
        }
        return;
    }

    const StepAction& step = m_steps[m_currentIndex];
    emit stepStarted(m_currentIndex, step);
    
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (!engine) {
        emit errorOccurred(m_currentIndex, "Motion Engine Not Found");
        stop();
        return;
    }

    switch (step.type) {
        case StepType::AbsoluteMove:
            engine->moveAbs(step.axis, step.target, step.velocity);
            break;
        case StepType::RelativeMove:
            engine->moveRel(step.axis, step.target, step.velocity);
            break;
        case StepType::LineInterpolation:
            engine->lineInterpolation(step.coordSystem, step.multiAxis, step.multiTarget, step.velocity);
            break;
        case StepType::ArcInterpolation:
            engine->arcInterpolation(step.coordSystem, step.multiAxis, step.multiTarget, step.arcRadius, step.arcDir, step.velocity);
            break;
        case StepType::Wait:
            QTimer::singleShot(step.delayMs, this, &StepSequenceManager::checkCompletion);
            return;
        default:
            break;
    }

    // For move commands, we need to poll for completion
    m_checkTimer->start(50); 
}

void StepSequenceManager::checkCompletion()
{
    if (!m_running || m_paused) return;

    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (!engine) return;

    const StepAction& step = m_steps[m_currentIndex];
    
    bool completed = false;
    if (step.type == StepType::Wait) {
        completed = true;
    } else if (step.type == StepType::LineInterpolation || step.type == StepType::ArcInterpolation) {
        completed = engine->isInterpolationDone(step.coordSystem);
    } else {
        AxisState state = engine->getAxisState(step.axis);
        if (!state.isMoving) {
            completed = true;
        }
    }

    if (completed) {
        m_checkTimer->stop();
        emit stepFinished(m_currentIndex, step);
        
        m_currentIndex++;
        if (m_currentIndex < m_steps.size()) {
            // Add Dwell time if specified
            if (step.delayMs > 0) {
                QTimer::singleShot(step.delayMs, this, &StepSequenceManager::processNext);
            } else {
                processNext();
            }
        } else {
            stop();
            emit sequenceFinished();
        }
    }
}
