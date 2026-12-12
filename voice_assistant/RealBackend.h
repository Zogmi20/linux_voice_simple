#ifndef REALBACKEND_H
#define REALBACKEND_H

#include "IBackend.h"
#include <QLocalSocket>
#include <QProcess>
#include <QString>
#include <QByteArray>

class RealBackend : public IBackend {
    Q_OBJECT
public:
    explicit RealBackend(QObject *parent = nullptr);

    // 必须重写基类 IBackend 的所有纯虚函数
    void startWake() override;
    void stopWake() override;
    void startRecord() override;
    void stopRecord() override;
    void sendAsr(const QByteArray &audioData) override;
    void sendLlm(const QString &text) override;
    void sendTts(const QString &text) override;

    // 配置同步（给底层 C 端发送密钥）
    void setConfig(const QString &baiduKey, const QString &baiduSecret, const QString &zhipuKey) override;

private:
    // 解析从 C 端 Socket 发来的数据
    void parseMessage(const QString &msg);

    // 成员变量
    QLocalSocket *m_socket = nullptr;
    QProcess *m_cProcess = nullptr;
};

#endif // REALBACKEND_H
