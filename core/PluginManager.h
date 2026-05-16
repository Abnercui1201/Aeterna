#ifndef PLUGINMANAGER_H
#define PLUGINMANAGER_H

#include <QObject>
#include <QString>
#include <QPair>
#include <QPluginLoader>
#include <QMap>
#include "IMotionEngine.h"

/**
 * @brief Manages dynamic loading/unloading of motion engine plugins
 * Implements the "Hot-Swap" feature.
 */
class PluginManager : public QObject {
    Q_OBJECT
public:
    static PluginManager& instance() {
        static PluginManager _instance;
        return _instance;
    }

    /**
     * @brief Load a motion engine plugin from a DLL/so file
     * @param path Full path to the plugin binary
     * @return Pointer to the engine, or nullptr if failed
     */
    IMotionEngine* loadEngine(const QString& path);

    /**
     * @brief Unload the current engine and free resources
     */
    void unloadEngine(const QString& name);

    /**
     * @brief Get a list of loaded plugins
     */
    QStringList loadedPlugins() const { return m_loaders.keys(); }

private:
    PluginManager(QObject* parent = nullptr) : QObject(parent) {}
    QMap<QString, QPluginLoader*> m_loaders;
    QMap<QString, IMotionEngine*> m_engines;
};

#endif // PLUGINMANAGER_H
