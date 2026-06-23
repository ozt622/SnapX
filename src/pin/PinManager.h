#ifndef PINMANAGER_H
#define PINMANAGER_H

#include <QObject>
#include <QList>

class PinWindow;
class QPixmap;

class PinManager : public QObject {
    Q_OBJECT
public:
    explicit PinManager(QObject* parent = nullptr);
    ~PinManager();

    PinWindow* createPin(const QPixmap& pixmap);
    void closeAll();
    QList<PinWindow*> activePins() const;

private:
    QList<PinWindow*> m_pins;
};

#endif
