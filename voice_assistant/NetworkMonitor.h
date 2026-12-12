#ifndef NETWORKMONITOR_H
#define NETWORKMONITOR_H

#include <QObject>

class NetworkMonitor : public QObject {
    Q_OBJECT
public:
    explicit NetworkMonitor(QObject *parent = nullptr);
    void start(int intervalMs = 10000);
    bool isOnline() const { return m_online; }

signals:
    void onlineChanged(bool online);

private:
    void check();
    bool m_online = true;
};

#endif
