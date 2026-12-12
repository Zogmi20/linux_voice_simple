#ifndef MOCKBACKEND_H
#define MOCKBACKEND_H
#include "IBackend.h"

class MockBackend : public IBackend {
    Q_OBJECT
public:
    explicit MockBackend(QObject *parent = nullptr) : IBackend(parent) {}
    void startWake()   override;
    void stopWake()    override;
    void startRecord() override;
    void stopRecord()  override;
    void sendAsr(const QByteArray &) override;
    void sendLlm(const QString &)    override;
    void sendTts(const QString &)    override;
    void setConfig(const QString &, const QString &, const QString &) override {} // 直接写空实现
private:
    void setState(VoiceState s);
};
#endif
