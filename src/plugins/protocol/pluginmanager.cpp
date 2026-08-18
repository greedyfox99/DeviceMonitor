#include "pluginmanager.h"

#include "pluginapi.h"

#include <QDir>
#include <QPluginLoader>

PluginManager::PluginManager(QObject *parent) : QObject(parent) {}

void PluginManager::registerProtocol(IProtocolPlugin *plugin)
{
    if (!plugin || protocol(plugin->key()))
        return;
    protocols.append(plugin);
    emit pluginLoaded(plugin->key(), plugin->displayName());
}

IProtocolPlugin *PluginManager::protocol(const QString &key) const
{
    for (IProtocolPlugin *plugin : protocols) {
        if (plugin->key() == key)
            return plugin;
    }
    return nullptr;
}

QStringList PluginManager::protocolKeys() const
{
    QStringList keys;
    for (IProtocolPlugin *plugin : protocols)
        keys.append(plugin->key());
    return keys;
}

int PluginManager::loadExternalPlugins(const QString &directoryPath)
{
    int loaded = 0;
    const QDir directory(directoryPath);
    for (const QString &filePath : directory.entryList(QDir::Files)) {
        auto *loader = new QPluginLoader(directory.absoluteFilePath(filePath), this);
        QObject *instance = loader->instance();
        if (!instance) {
            emit pluginError(QString("插件加载失败：%1").arg(loader->errorString()));
            loader->deleteLater();
            continue;
        }
        auto *plugin = qobject_cast<IProtocolPlugin *>(instance);
        if (!plugin) {
            emit pluginError(QString("插件接口不匹配：%1").arg(filePath));
            loader->deleteLater();
            continue;
        }
        loaders.append(loader);
        registerProtocol(plugin);
        ++loaded;
    }
    return loaded;
}
