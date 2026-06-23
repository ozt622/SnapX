#include "GlobalHotkeyManager.h"
#include <QAbstractEventDispatcher>
#include <QDebug>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

GlobalHotkeyManager* GlobalHotkeyManager::s_instance = nullptr;

GlobalHotkeyManager::GlobalHotkeyManager(QObject* parent)
    : QObject(parent)
{
    QAbstractEventDispatcher::instance()->installNativeEventFilter(this);
}

GlobalHotkeyManager::~GlobalHotkeyManager()
{
    unregisterAll();
    QAbstractEventDispatcher::instance()->removeNativeEventFilter(this);
}

GlobalHotkeyManager* GlobalHotkeyManager::instance()
{
    if (!s_instance) {
        s_instance = new GlobalHotkeyManager();
    }
    return s_instance;
}

bool GlobalHotkeyManager::registerHotkey(const QString& id, const QKeySequence& keySequence)
{
    if (keySequence.isEmpty() || m_hotkeyIds.contains(id)) {
        return false;
    }

    QKeyCombination combo = keySequence[0];
    UINT modifiers = qtModsToWinMods(combo.keyboardModifiers());
    UINT vk = qtKeyToWinVk(combo.key());

    unsigned int nativeId = m_nextId++;
    BOOL ok = ::RegisterHotKey(nullptr, nativeId, modifiers, vk);

    if (ok) {
        m_hotkeyIds[id] = nativeId;
        m_nativeToId[nativeId] = id;
        qDebug() << "Registered hotkey:" << id << keySequence.toString();
        return true;
    }

    qWarning() << "Failed to register hotkey:" << id;
    return false;
}

void GlobalHotkeyManager::unregisterHotkey(const QString& id)
{
    if (!m_hotkeyIds.contains(id)) return;

    unsigned int nativeId = m_hotkeyIds[id];
    ::UnregisterHotKey(nullptr, nativeId);
    m_nativeToId.remove(nativeId);
    m_hotkeyIds.remove(id);
}

void GlobalHotkeyManager::unregisterAll()
{
    for (auto it = m_hotkeyIds.begin(); it != m_hotkeyIds.end(); ++it) {
        ::UnregisterHotKey(nullptr, it.value());
    }
    m_hotkeyIds.clear();
    m_nativeToId.clear();
}

bool GlobalHotkeyManager::nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result)
{
    Q_UNUSED(eventType)
    Q_UNUSED(result)

    MSG* msg = static_cast<MSG*>(message);
    if (msg->message == WM_HOTKEY) {
        unsigned int nativeId = static_cast<unsigned int>(msg->wParam);
        if (m_nativeToId.contains(nativeId)) {
            emit hotkeyActivated(m_nativeToId[nativeId]);
            return true;
        }
    }
    return false;
}

UINT GlobalHotkeyManager::qtModsToWinMods(Qt::KeyboardModifiers mods) const
{
    UINT result = 0;
    if (mods & Qt::AltModifier)     result |= MOD_ALT;
    if (mods & Qt::ControlModifier) result |= MOD_CONTROL;
    if (mods & Qt::ShiftModifier)   result |= MOD_SHIFT;
    if (mods & Qt::MetaModifier)    result |= MOD_WIN;
    return result;
}

UINT GlobalHotkeyManager::qtKeyToWinVk(Qt::Key key) const
{
    // Map common keys to Windows virtual key codes
    switch (key) {
    case Qt::Key_A: return 'A';
    case Qt::Key_B: return 'B';
    case Qt::Key_C: return 'C';
    case Qt::Key_D: return 'D';
    case Qt::Key_E: return 'E';
    case Qt::Key_F: return 'F';
    case Qt::Key_G: return 'G';
    case Qt::Key_H: return 'H';
    case Qt::Key_I: return 'I';
    case Qt::Key_J: return 'J';
    case Qt::Key_K: return 'K';
    case Qt::Key_L: return 'L';
    case Qt::Key_M: return 'M';
    case Qt::Key_N: return 'N';
    case Qt::Key_O: return 'O';
    case Qt::Key_P: return 'P';
    case Qt::Key_Q: return 'Q';
    case Qt::Key_R: return 'R';
    case Qt::Key_S: return 'S';
    case Qt::Key_T: return 'T';
    case Qt::Key_U: return 'U';
    case Qt::Key_V: return 'V';
    case Qt::Key_W: return 'W';
    case Qt::Key_X: return 'X';
    case Qt::Key_Y: return 'Y';
    case Qt::Key_Z: return 'Z';
    case Qt::Key_0: return '0';
    case Qt::Key_1: return '1';
    case Qt::Key_2: return '2';
    case Qt::Key_3: return '3';
    case Qt::Key_4: return '4';
    case Qt::Key_5: return '5';
    case Qt::Key_6: return '6';
    case Qt::Key_7: return '7';
    case Qt::Key_8: return '8';
    case Qt::Key_9: return '9';
    case Qt::Key_F1:  return VK_F1;
    case Qt::Key_F2:  return VK_F2;
    case Qt::Key_F3:  return VK_F3;
    case Qt::Key_F4:  return VK_F4;
    case Qt::Key_F5:  return VK_F5;
    case Qt::Key_F6:  return VK_F6;
    case Qt::Key_F7:  return VK_F7;
    case Qt::Key_F8:  return VK_F8;
    case Qt::Key_F9:  return VK_F9;
    case Qt::Key_F10: return VK_F10;
    case Qt::Key_F11: return VK_F11;
    case Qt::Key_F12: return VK_F12;
    case Qt::Key_Space:      return VK_SPACE;
    case Qt::Key_Escape:     return VK_ESCAPE;
    case Qt::Key_Enter:
    case Qt::Key_Return:     return VK_RETURN;
    case Qt::Key_Tab:        return VK_TAB;
    case Qt::Key_Backspace:  return VK_BACK;
    case Qt::Key_Print:      return VK_SNAPSHOT;
    case Qt::Key_Pause:      return VK_PAUSE;
    case Qt::Key_Insert:     return VK_INSERT;
    case Qt::Key_Delete:     return VK_DELETE;
    case Qt::Key_Home:       return VK_HOME;
    case Qt::Key_End:        return VK_END;
    case Qt::Key_PageUp:     return VK_PRIOR;
    case Qt::Key_PageDown:   return VK_NEXT;
    case Qt::Key_Left:       return VK_LEFT;
    case Qt::Key_Right:      return VK_RIGHT;
    case Qt::Key_Up:         return VK_UP;
    case Qt::Key_Down:       return VK_DOWN;
    default:
        qWarning() << "Unmapped Qt key:" << key;
        return 0;
    }
}
