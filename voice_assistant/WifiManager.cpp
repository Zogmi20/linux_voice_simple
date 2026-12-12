#include "WifiManager.h"
#include <QProcess>
#include <QTimer>

WifiManager::WifiManager(QObject *parent) : QObject(parent) {
    auto *t = new QTimer(this);
    connect(t, &QTimer::timeout, this, &WifiManager::queryStatus);
    t->start(5000);
}

QString WifiManager::runCmd(const QString &program, const QStringList &args) {
    QProcess p;
    p.start(program, args);
    if (!p.waitForStarted(1000)) return QString();   // 命令不存在
    p.waitForFinished(5000);
    return QString::fromUtf8(p.readAllStandardOutput());
}

void WifiManager::scan() {
    QString out = runCmd("wpa_cli", {"-i", m_iface, "scan_results"});

    QList<WifiAp> list;
    if (out.isEmpty()) {
        // PC 降级：没有 wpa_cli，返回假数据看 UI
        list.append({"Home-WiFi", 85, true});
        list.append({"Starbucks-Free", 60, false});
        list.append({"TP-LINK_5G", 45, true});
    } else {
        for (const QString &line : out.split('\n', QString::SkipEmptyParts)) {
            if (line.startsWith("bssid") || line.startsWith("Selected")) continue;
            QStringList f = line.split('\t');
            if (f.size() < 5) continue;
            WifiAp ap;
            ap.ssid    = f[4].trimmed();
            ap.signal  = qBound(0, f[2].toInt() + 100, 100);
            ap.secured = f[3].contains("WPA") || f[3].contains("WEP");
            if (!ap.ssid.isEmpty()) list.append(ap);
        }
    }
    emit apListUpdated(
                list);
}

void WifiManager::connectToAp(const QString &ssid, const QString &pwd) {
    QString id = runCmd("wpa_cli", {"-i", m_iface, "add_network"}).trimmed();
    if (id.isEmpty()) {   // PC 降级
        emit connectResult(true, "（PC 模拟）连接成功：" + ssid);
        emit statusChanged(true, ssid, "192.168.1.100");
        return;
    }
    runCmd("wpa_cli", {"-i", m_iface, "set_network", id, "ssid", "\"" + ssid + "\""});
    runCmd("wpa_cli", {"-i", m_iface, "set_network", id, "psk",  "\"" + pwd + "\""});
    QString r = runCmd("wpa_cli", {"-i", m_iface, "enable_network", id});
    runCmd("wpa_cli", {"-i", m_iface, "save_config"});
    bool ok = r.contains("OK");
    emit connectResult(ok, ok ? "连接成功" : "连接失败");
    if (ok) { runCmd("udhcpc", {"-i", m_iface, "-n", "-q"}); queryStatus(); }
}

void WifiManager::disconnectAp() {
    runCmd("wpa_cli", {"-i", m_iface, "disconnect"});
    emit statusChanged(false, "", "");
}

void WifiManager::queryStatus() {
    QString out = runCmd("wpa_cli", {"-i", m_iface, "status"});
    bool connected = out.contains("wpa_state=COMPLETED");
    QString ssid, ip;
    for (const QString &line : out.split('\n')) {
        if (line.startsWith("ssid=")) ssid = line.mid(5).trimmed();
        if (line.startsWith("ip_address=")) ip = line.mid(11).trimmed();
    }
    emit statusChanged(connected, ssid, ip);
}
