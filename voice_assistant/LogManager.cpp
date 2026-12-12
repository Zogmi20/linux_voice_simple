#include "LogManager.h"
#include <QDateTime>

LogManager* LogManager::instance() {
    static LogManager inst;
    return &inst;
}

LogManager::LogManager() {
    m_file.setFileName("app.log");
    m_file.open(QIODevice::Append | QIODevice::Text);
    m_stream.setDevice(&m_file);
}

void LogManager::log(const QString &tag, const QString &msg) {
    QString ts = QDateTime::currentDateTime().toString("hh:mm:ss");
    m_stream << ts << " [" << tag << "] " << msg << "\n";
    m_stream.flush();
    emit newLog(tag, msg, ts);
}
