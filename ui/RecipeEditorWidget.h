#ifndef RECIPEEDITORWIDGET_H
#define RECIPEEDITORWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QFileDialog>
#include <QMessageBox>
#include "core/RecipeManager.h"
#include "core/StationDef.h"

class RecipeEditorWidget : public QWidget {
    Q_OBJECT
public:
    explicit RecipeEditorWidget(RecipeManager* recipeMgr, const StationDef& stationDef,
                                 QWidget* parent = nullptr)
        : QWidget(parent), m_recipeMgr(recipeMgr), m_stationDef(stationDef) {
        setupUI();
        loadRecipeList();
    }

    void setStationDef(const StationDef& def) {
        m_stationDef = def;
        loadRecipeList();
    }

private:
    void setupUI() {
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);

        QHBoxLayout* topLayout = new QHBoxLayout();
        topLayout->addWidget(new QLabel("配方:"));
        m_comboRecipe = new QComboBox();
        m_comboRecipe->setMinimumWidth(150);
        topLayout->addWidget(m_comboRecipe);

        QPushButton* btnLoad = new QPushButton("加载");
        QPushButton* btnSave = new QPushButton("保存");
        QPushButton* btnActivate = new QPushButton("激活");
        QPushButton* btnImport = new QPushButton("导入");
        QPushButton* btnExport = new QPushButton("导出");
        topLayout->addWidget(btnLoad);
        topLayout->addWidget(btnSave);
        topLayout->addWidget(btnActivate);
        topLayout->addWidget(btnImport);
        topLayout->addWidget(btnExport);
        topLayout->addStretch();

        m_activeLabel = new QLabel("");
        m_activeLabel->setStyleSheet("color:#40a040; font-weight:bold;");
        topLayout->addWidget(m_activeLabel);
        layout->addLayout(topLayout);

        m_table = new QTableWidget(0, 3, this);
        m_table->setHorizontalHeaderLabels({"参数名称", "数据类型", "值"});
        m_table->horizontalHeader()->setStretchLastSection(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_table->setColumnWidth(1, 100);
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->verticalHeader()->setVisible(false);
        layout->addWidget(m_table);

        connect(m_comboRecipe, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &RecipeEditorWidget::loadSelectedRecipe);

        connect(btnSave, &QPushButton::clicked, this, &RecipeEditorWidget::saveCurrentRecipe);

        connect(btnLoad, &QPushButton::clicked, this, [this]() {
            loadRecipeList();
            int idx = m_comboRecipe->currentIndex();
            if (idx >= 0) {
                loadRecipeToTable(m_comboRecipe->currentText());
            }
        });

        connect(btnActivate, &QPushButton::clicked, this, [this]() {
            QString name = m_comboRecipe->currentText();
            if (!name.isEmpty() && m_recipeMgr->activateRecipe(name)) {
                refreshActiveLabel();
            }
        });

        connect(btnImport, &QPushButton::clicked, this, [this]() {
            QString path = QFileDialog::getOpenFileName(this, "导入配方", "", "Recipe Files (*.recipe)");
            if (!path.isEmpty()) {
                if (m_recipeMgr->loadFromFile(path)) {
                    loadRecipeList();
                }
            }
        });

        connect(btnExport, &QPushButton::clicked, this, [this]() {
            saveCurrentRecipe();
            QString path = QFileDialog::getSaveFileName(this, "导出配方", "", "Recipe Files (*.recipe)");
            if (!path.isEmpty()) {
                m_recipeMgr->saveToFile(path);
            }
        });

        refreshActiveLabel();
    }

    void loadRecipeList() {
        m_comboRecipe->blockSignals(true);
        m_comboRecipe->clear();
        QStringList names = m_recipeMgr->recipeNames();
        m_comboRecipe->addItems(names);

        QString active = m_recipeMgr->activeRecipeName();
        if (!active.isEmpty()) {
            int idx = m_comboRecipe->findText(active);
            if (idx >= 0) m_comboRecipe->setCurrentIndex(idx);
        }
        m_comboRecipe->blockSignals(false);

        if (m_comboRecipe->count() > 0) {
            loadRecipeToTable(m_comboRecipe->currentText());
        }
        refreshActiveLabel();
    }

    void loadSelectedRecipe(int) {
        QString name = m_comboRecipe->currentText();
        if (!name.isEmpty()) loadRecipeToTable(name);
    }

    void loadRecipeToTable(const QString& recipeName) {
        const Recipe* recipe = m_recipeMgr->findRecipe(recipeName);
        if (!recipe) {
            buildEmptyTable();
            return;
        }

        m_table->setRowCount(0);
        for (const auto& paramDef : m_stationDef.parameters) {
            int row = m_table->rowCount();
            m_table->insertRow(row);
            m_table->setItem(row, 0, new QTableWidgetItem(paramDef.name));
            m_table->setItem(row, 1, new QTableWidgetItem(paramDef.dataType));

            QVariant val = recipe->values.value(paramDef.name, paramDef.defaultValue);
            QTableWidgetItem* valueItem = new QTableWidgetItem(val.toString());
            m_table->setItem(row, 2, valueItem);
        }
    }

    void buildEmptyTable() {
        m_table->setRowCount(0);
        for (const auto& paramDef : m_stationDef.parameters) {
            int row = m_table->rowCount();
            m_table->insertRow(row);
            m_table->setItem(row, 0, new QTableWidgetItem(paramDef.name));
            m_table->setItem(row, 1, new QTableWidgetItem(paramDef.dataType));
            m_table->setItem(row, 2, new QTableWidgetItem(paramDef.defaultValue));
        }
    }

    void saveCurrentRecipe() {
        QString name = m_comboRecipe->currentText();
        if (name.isEmpty()) {
            QMessageBox::warning(this, "保存失败", "请先选择或创建配方");
            return;
        }

        Recipe recipe;
        recipe.name = name;
        for (int row = 0; row < m_table->rowCount(); row++) {
            QTableWidgetItem* nameItem = m_table->item(row, 0);
            QTableWidgetItem* valueItem = m_table->item(row, 2);
            if (nameItem && valueItem) {
                recipe.values[nameItem->text()] = valueItem->text();
            }
        }
        m_recipeMgr->addRecipe(recipe);
    }

    void refreshActiveLabel() {
        QString active = m_recipeMgr->activeRecipeName();
        m_activeLabel->setText(active.isEmpty() ? "" : QString("当前: %1").arg(active));
    }

    RecipeManager* m_recipeMgr;
    StationDef m_stationDef;
    QTableWidget* m_table;
    QComboBox* m_comboRecipe;
    QLabel* m_activeLabel;
};

#endif