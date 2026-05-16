#ifndef RECIPEMANAGER_H
#define RECIPEMANAGER_H

#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include "core/StationDef.h"

class RecipeManager : public QObject {
    Q_OBJECT
public:
    explicit RecipeManager(QObject* parent = nullptr) : QObject(parent) {}

    bool loadFromFile(const QString& filePath) {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) return false;
        QByteArray data = file.readAll();
        file.close();

        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(data, &error);
        if (error.error != QJsonParseError::NoError) return false;

        QJsonObject root = doc.object();

        m_stationName = root["station"].toString();

        m_recipes.clear();
        QJsonArray recipesArr = root["recipes"].toArray();
        for (const auto& val : recipesArr) {
            QJsonObject recipeObj = val.toObject();
            Recipe recipe;
            recipe.name = recipeObj["name"].toString();

            QJsonObject valuesObj = recipeObj["values"].toObject();
            for (auto it = valuesObj.begin(); it != valuesObj.end(); ++it) {
                recipe.values[it.key()] = it.value().toVariant();
            }
            m_recipes.append(recipe);
        }

        m_activeRecipeName = root["activeRecipe"].toString();
        emit recipesLoaded(m_stationName);
        return true;
    }

    bool saveToFile(const QString& filePath) const {
        QJsonObject root;
        root["station"] = m_stationName;

        QJsonArray recipesArr;
        for (const auto& recipe : m_recipes) {
            QJsonObject recipeObj;
            recipeObj["name"] = recipe.name;

            QJsonObject valuesObj;
            for (auto it = recipe.values.begin(); it != recipe.values.end(); ++it) {
                valuesObj[it.key()] = QJsonValue::fromVariant(it.value());
            }
            recipeObj["values"] = valuesObj;
            recipesArr.append(recipeObj);
        }
        root["recipes"] = recipesArr;
        root["activeRecipe"] = m_activeRecipeName;

        QJsonDocument doc(root);
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly)) return false;
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        return true;
    }

    void setStationName(const QString& name) { m_stationName = name; }
    QString stationName() const { return m_stationName; }

    void addRecipe(const Recipe& recipe) {
        for (int i = 0; i < m_recipes.size(); i++) {
            if (m_recipes[i].name == recipe.name) {
                m_recipes[i] = recipe;
                return;
            }
        }
        m_recipes.append(recipe);
    }

    void removeRecipe(const QString& name) {
        for (int i = 0; i < m_recipes.size(); i++) {
            if (m_recipes[i].name == name) {
                m_recipes.removeAt(i);
                if (m_activeRecipeName == name) m_activeRecipeName.clear();
                return;
            }
        }
    }

    const Recipe* findRecipe(const QString& name) const {
        for (const auto& r : m_recipes) {
            if (r.name == name) return &r;
        }
        return nullptr;
    }

    QStringList recipeNames() const {
        QStringList names;
        for (const auto& r : m_recipes) names.append(r.name);
        return names;
    }

    bool activateRecipe(const QString& name) {
        const Recipe* recipe = findRecipe(name);
        if (!recipe) return false;
        m_activeRecipeName = name;
        emit recipeActivated(name);
        return true;
    }

    const Recipe* activeRecipe() const {
        return findRecipe(m_activeRecipeName);
    }

    QString activeRecipeName() const { return m_activeRecipeName; }

    QVariant getValue(const QString& paramName, const QVariant& defaultValue = QVariant()) const {
        const Recipe* recipe = activeRecipe();
        if (!recipe) return defaultValue;
        auto it = recipe->values.find(paramName);
        if (it != recipe->values.end()) return it.value();
        return defaultValue;
    }

    void setValue(const QString& recipeName, const QString& paramName, const QVariant& value) {
        for (auto& recipe : m_recipes) {
            if (recipe.name == recipeName) {
                recipe.values[paramName] = value;
                return;
            }
        }
    }

signals:
    void recipesLoaded(const QString& stationName);
    void recipeActivated(const QString& name);
    void recipeSaved(const QString& filePath);

private:
    QString m_stationName;
    QList<Recipe> m_recipes;
    QString m_activeRecipeName;
};

#endif