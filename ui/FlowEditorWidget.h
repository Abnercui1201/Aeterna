#ifndef FLOWEDITORWIDGET_H
#define FLOWEDITORWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QListWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QSplitter>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMimeData>
#include <QDrag>
#include <QApplication>
#include <QComboBox>
#include <memory>
#include <QMap>

namespace QtNodes {
class FlowScene;
class FlowView;
class DataModelRegistry;
}

class StationGroupExecutor;
class FlowCompiler;
class CompiledFlow;

// 单个工位的流程编辑面板
class StationFlowPanel : public QWidget {
    Q_OBJECT
public:
    explicit StationFlowPanel(const QString& stationName,
                              std::shared_ptr<QtNodes::DataModelRegistry> registry,
                              QWidget* parent = nullptr);
    ~StationFlowPanel();

    QString stationName() const { return m_stationName; }
    QtNodes::FlowScene* flowScene() const { return m_flowScene; }
    QtNodes::FlowView* flowView() const { return m_flowView; }

    QJsonObject exportToJson() const;
    void importFromJson(const QJsonObject& json);
    void clearCanvas();

signals:
    void flowGraphChanged(const QString& stationName);

private:
    void setupUI();
    void setupToolbox();

    QString m_stationName;
    QtNodes::FlowScene* m_flowScene = nullptr;
    QtNodes::FlowView* m_flowView = nullptr;
    QListWidget* m_palette = nullptr;
    QLineEdit* m_editFlowName = nullptr;
};

// 多工位流程编辑器（含工位标签页）
class FlowEditorWidget : public QWidget {
    Q_OBJECT
public:
    explicit FlowEditorWidget(QWidget* parent = nullptr);
    ~FlowEditorWidget();

    QJsonObject exportToJson() const;
    void importFromJson(const QJsonObject& json);
    void clearCanvas();

    // 多工位管理
    void addStation(const QString& stationName);
    void removeStation(const QString& stationName);
    QStringList stationNames() const;

    // 编译和运行
    void setStationGroupExecutor(StationGroupExecutor* executor);
    bool compileAndRun();
    bool compileAll();

signals:
    void flowGraphChanged();
    void stationAdded(const QString& stationName);
    void stationRemoved(const QString& stationName);
    void compilationStarted();
    void compilationFinished(bool success, const QString& message);
    void executionStarted();
    void executionStopped();

private slots:
    void onStationChanged(int index);
    void onStationFlowGraphChanged(const QString& stationName);
    void onAddStationClicked();

private:
    void setupUI();
    void setupToolbar();
    void connectSignals();

    std::shared_ptr<QtNodes::DataModelRegistry> m_registry;
    QTabWidget* m_stationTabs = nullptr;
    QPushButton* m_btnAddStation = nullptr;
    QMap<QString, StationFlowPanel*> m_stationPanels;
    
    // 工具栏按钮
    QPushButton* m_btnCompile = nullptr;
    QPushButton* m_btnRun = nullptr;
    QPushButton* m_btnStop = nullptr;
    
    // 编译和运行状态
    StationGroupExecutor* m_executor = nullptr;
    bool m_isRunning = false;
};

#endif // FLOWEDITORWIDGET_H
