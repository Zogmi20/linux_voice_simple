#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QString>

class ConfigManager {
public:
    static ConfigManager& instance();

    QString baiduKey() const;
    QString baiduSecret() const;
    QString deepseekKey() const;
    int     netTimeout() const;
    int     wakeThreshold() const;

private:
    ConfigManager() = default;
};

#endif
