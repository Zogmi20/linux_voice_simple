#include "MockBackend.h"
#include "LogManager.h"
#include <QTimer>

void MockBackend::setState(VoiceState s) { emit stateChanged(s); }

void MockBackend::startWake() {
    setState(VoiceState::Waking);
    LogManager::instance()->log("STATE", "Start wake listening");
    QTimer::singleShot(5000, this, [this]{
        emit wakeDetected();
        setState(VoiceState::Listening);
        LogManager::instance()->log("WAKE", "Wake word detected: Hello Xiaomi");
    });
}
void MockBackend::stopWake() {
    setState(VoiceState::Idle);
    LogManager::instance()->log("WAKE", "Stop wake");
}
void MockBackend::startRecord() {
    setState(VoiceState::Listening);
    LogManager::instance()->log("REC", "Start recording");
}
void MockBackend::stopRecord() { sendAsr(QByteArray(16000, 0)); }
void MockBackend::sendAsr(const QByteArray &) {
    setState(VoiceState::Recognizing);
    QTimer::singleShot(800, this, [this]{
        QString text = "What's the weather like in Shenzhen? (mock)";
        emit asrFinished(text);
        LogManager::instance()->log("ASR", text);
    });
}
void MockBackend::sendLlm(const QString &userText) {
    setState(VoiceState::Thinking);
    QTimer::singleShot(1200, this, [this, userText]{
        QString reply = "Received: \"" + userText + "\". This is a mock reply.";
        emit llmFinished(reply);
        emit rawNetLog("POST", "https://api.deepseek.com", 200,
                       "{\"reply\":\"mock\"}");
        LogManager::instance()->log("LLM", reply);
    });
}
void MockBackend::sendTts(const QString &text) {
    setState(VoiceState::Speaking);
    QTimer::singleShot(1500, this, [this, text]{
        emit ttsFinished(QByteArray(8000, 0));
        LogManager::instance()->log("TTS", "Synthesis complete: " + text.left(20));
        setState(VoiceState::Idle);
    });
}
