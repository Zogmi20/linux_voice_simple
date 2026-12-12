#ifndef WIFIMANAGER_H
#define WIFIMANAGER_H

#include <QObject>
#include <QStringList>
#include <QList>

struct WifiAp {
    QString ssid;
    int     signal;    // 0-100
    bool    secured;
};

class WifiManager : public QObject {
    Q_OBJECT
public:
    explicit WifiManager(QObject *parent = nullptr);

    void scan();
    void connectToAp(const QString &ssid, const QString &pwd);
    void disconnectAp();
    void queryStatus();

signals:
    void apListUpdated(const QList<WifiAp> &list);
    void connectResult(bool ok, const QString &msg);
    void statusChanged(bool connected, const QString &ssid, const QString &ip);

private:
    QString runCmd(const QString &program, const QStringList &args);
    QString m_iface = "wlan0";
};

#endif
