#include "PinManager.h"
#include "PinWindow.h"
#include <QPixmap>

PinManager::PinManager(QObject* parent)
    : QObject(parent)
{
}

PinManager::~PinManager()
{
    closeAll();
}

PinWindow* PinManager::createPin(const QPixmap& pixmap)
{
    if (pixmap.isNull()) return nullptr;

    auto* pin = new PinWindow(pixmap);
    connect(pin, &PinWindow::destroyed, this, [this, pin]() {
        m_pins.removeAll(pin);
    });

    m_pins.append(pin);
    pin->show();
    return pin;
}

void PinManager::closeAll()
{
    auto pins = m_pins;
    for (auto* pin : pins) {
        pin->close();
    }
    m_pins.clear();
}

QList<PinWindow*> PinManager::activePins() const
{
    return m_pins;
}
