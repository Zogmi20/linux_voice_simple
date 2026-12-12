#ifndef IBACKEND_H
#define IBACKEND_H

#include <QObject>
#include <QByteArray>
#include <QString>

enum class VoiceState {
    Idle, Waking, Listening, Recognizing, Thinking, Speaking, Error
};

class IBackend : public QObject {
    Q_OBJECT
public:
    explicit IBackend(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~IBackend() = default;

    // UI -> 后端
    virtual void startWake()   = 0;
    virtual void stopWake()    = 0;
    virtual void startRecord() = 0;
    virtual void stopRecord()  = 0;
    virtual void sendAsr(const QByteArray &pcm) = 0;
    virtual void sendLlm(const QString &userText) = 0;
    virtual void sendTts(const QString &text) = 0;
    virtual void setConfig(const QString &baiduKey, const QString &baiduSecret, const QString &zhipuKey) = 0;

signals:
    // 后端 -> UI
    void stateChanged(VoiceState state);
    void wakeDetected();
    void asrFinished(const QString &text);
    void llmFinished(const QString &reply);
    void ttsFinished(const QByteArray &pcm);
    void daemonStatusChanged(bool online);
    void errorOccurred(const QString &msg);
    void rawNetLog(const QString &method, const QString &url,
                   int code, const QString &body);
    void netDebugLog(const QString &msg);
};

#endif
