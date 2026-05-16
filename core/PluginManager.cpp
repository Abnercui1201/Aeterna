#include "PluginManager.h"
#include <QDebug>
#include <QDir>
#include "ServiceBus.h"

IMotionEngine* PluginManager::loadEngine(const QString& path) {
    QString fileName = QFileInfo(path).fileName();
    
    // 1. Unload any existing engine first (this will close the board)
    if (!m_loaders.isEmpty()) {
        QString currentPlugin = m_loaders.keys().first();
        qInfo() << "Unloading existing plugin before loading new one:" << currentPlugin;
        unloadEngine(currentPlugin);
    }

    // 2. Create Loader
    QPluginLoader* loader = new QPluginLoader(path, this);
    loader->setLoadHints(QLibrary::ResolveAllSymbolsHint);
    QObject* plugin = loader->instance();
    
    if (plugin) {
        IMotionEngine* engine = qobject_cast<IMotionEngine*>(plugin);
        if (engine) {
            m_loaders[fileName] = loader;
            m_engines[fileName] = engine;
            
            // Register to ServiceBus for discovery
            ServiceBus::instance().registerService("MotionEngine", dynamic_cast<QObject*>(engine));
            
            qInfo() << "Successfully loaded motion engine plugin:" << path;
            return engine;
        } else {
            qWarning() << "Plugin is not a valid IMotionEngine:" << path;
        }
    } else {
        qWarning() << "Failed to load plugin:" << loader->errorString();
    }

    loader->deleteLater();
    return nullptr;
}

void PluginManager::unloadEngine(const QString& name) {
    if (m_loaders.contains(name)) {
        // Unregister from ServiceBus first
        ServiceBus::instance().unregisterService("MotionEngine");
        
        QPluginLoader* loader = m_loaders.take(name);
        IMotionEngine* engine = m_engines.take(name);
        
        if (engine) {
            engine->release();
        }
        
        if (loader->unload()) {
            qInfo() << "Successfully unloaded plugin:" << name;
        } else {
            qWarning() << "Failed to unload plugin:" << name << loader->errorString();
        }
        loader->deleteLater();
    }
}
