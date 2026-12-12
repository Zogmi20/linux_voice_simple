#ifndef LOGMANAGER_H
#define LOGMANAGER_H

#include <QObject>
#include <QFile>
#include <QTextStream>

class LogManager : public QObject {
    Q_OBJECT
public:
    static LogManager* instance();
    void log(const QString &tag, const QString &msg);

signals:
    void newLog(const QString &tag, const QString &msg, const QString &ts);

private:
    LogManager();
    QFile m_file;
    QTextStream m_stream;
};

#endif
