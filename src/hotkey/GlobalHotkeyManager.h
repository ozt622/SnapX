#ifndef GLOBALHOTKEYMANAGER_H
#define GLOBALHOTKEYMANAGER_H

#include <QObject>
#include <QHash>
#include <QKeySequence>
#include <QAbstractNativeEventFilter>
#include <windows.h>

class GlobalHotkeyManager : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT

public:
    static GlobalHotkeyManager* instance();

    bool registerHotkey(const QString& id, const QKeySequence& keySequence);
    void unregisterHotkey(const QString& id);
    void unregisterAll();

signals:
    void hotkeyActivated(const QString& id);

protected:
    bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override;

private:
    explicit GlobalHotkeyManager(QObject* parent = nullptr);
    ~GlobalHotkeyManager();

    UINT qtModsToWinMods(Qt::KeyboardModifiers mods) const;
    UINT qtKeyToWinVk(Qt::Key key) const;

    QHash<QString, unsigned int> m_hotkeyIds;   // id -> native id
    QHash<unsigned int, QString> m_nativeToId;  // native id -> id
    unsigned int m_nextId = 1;
    static GlobalHotkeyManager* s_instance;
};

#endif // GLOBALHOTKEYMANAGER_H
