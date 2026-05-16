#ifndef STEPSEQUENCEMANAGER_H
#define STEPSEQUENCEMANAGER_H

#include <QObject>
#include <QList>
#include <QTimer>
#include "StepAction.h"

/**
 * @brief 步骤顺序管理器
 * 负责执行、控制和监视步骤序列
 */
class StepSequenceManager : public QObject {
    Q_OBJECT
public:
    explicit StepSequenceManager(QObject* parent = nullptr);
    
    // 序列管理
    void setSteps(const QList<StepAction>& steps);
    void addStep(const StepAction& step);
    void clearSteps();
    
    // 执行控制
    void start();
    void pause();
    void stop();
    void stepForward(); ///< 执行下一步(单步模式)
    
    bool isRunning() const { return m_running; }
    int currentStepIndex() const { return m_currentIndex; }
    
signals:
    void stepStarted(int index, const StepAction& step);
    void stepFinished(int index, const StepAction& step);
    void sequenceFinished();
    void errorOccurred(int index, const QString& error);
    void statusChanged(const QString& status);
    
private slots:
    void processNext();
    void checkCompletion();
    
private:
    QList<StepAction> m_steps;
    int m_currentIndex;
    bool m_running;
    bool m_paused;
    QTimer* m_checkTimer;
    QString m_lastStatus;
};

#endif // STEPSEQUENCEMANAGER_H
