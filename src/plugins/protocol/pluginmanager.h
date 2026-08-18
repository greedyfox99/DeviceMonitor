#ifndef PLUGINMANAGER_H
#define PLUGINMANAGER_H

#include <QObject>
#include <QList>

class IProtocolPlugin;
class QPluginLoader;

class PluginManager : public QObject
{
    Q_OBJECT

public:
    explicit PluginManager(QObject *parent = nullptr);
    void registerProtocol(IProtocolPlugin *plugin);
    IProtocolPlugin *protocol(const QString &key) const;
    QStringList protocolKeys() const;
    int loadExternalPlugins(const QString &directoryPath);

signals:
    void pluginLoaded(const QString &key, const QString &name);
    void pluginError(const QString &message);

private:
    QList<IProtocolPlugin *> protocols;
    QList<QPluginLoader *> loaders;
};

#endif
