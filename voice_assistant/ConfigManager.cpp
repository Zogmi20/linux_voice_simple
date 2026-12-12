#include "ConfigManager.h"
#include <QSettings>

ConfigManager& ConfigManager::instance() {
    static ConfigManager c;
    return c;
}

static QSettings& s() {
    static QSettings inst("VoiceTerminal", "Frontend");
    return inst;
}

QString ConfigManager::baiduKey() const {
    return s().value("baidu/key").toString();
}
QString ConfigManager::baiduSecret() const {
    return s().value("baidu/secret").toString();
}
QString ConfigManager::deepseekKey() const {
    return s().value("deepseek/key").toString();
}
int ConfigManager::netTimeout() const {
    return s().value("net/timeout", 8000).toInt();
}
int ConfigManager::wakeThreshold() const {
    return s().value("wake/threshold", 60).toInt();
}
