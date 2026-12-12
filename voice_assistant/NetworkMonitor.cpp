#include "NetworkMonitor.h"
#include <QTimer>
#include <QUrl>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>

NetworkMonitor::NetworkMonitor(QObject *parent) : QObject(parent) {}

void NetworkMonitor::start(int intervalMs) {
    auto *t = new QTimer(this);
    connect(t, &QTimer::timeout, this, &NetworkMonitor::check);
    t->start(intervalMs);
    check();
}

void NetworkMonitor::check() {
    auto *nam = new QNetworkAccessManager(this);
    QNetworkRequest req(QUrl("https://www.baidu.com"));
    auto *reply = nam->head(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, nam]{
        bool ok = (reply->error() == QNetworkReply::NoError);
        if (ok != m_online) {
            m_online = ok;
            emit onlineChanged(ok);
        }
        reply->deleteLater();
        nam->deleteLater();
    });
}
