#include "RealBackend.h"
#include "LogManager.h"
#include <QDebug>
#include <QSettings>
#include <QTimer>
#include <QProcessEnvironment>
#include <QCoreApplication>
#include <QThread>
RealBackend::RealBackend(QObject *parent) : IBackend(parent) {
    m_socket = new QLocalSocket(this);

    // 1. 自动重连机制：如果 C 端断开（或 C 端重启），1 秒后自动尝试重连
    connect(m_socket, &QLocalSocket::disconnected, this, [this]() {
        qDebug() << "Socket 断开，尝试重连...";
        QTimer::singleShot(1000, this, [this]() {
            m_socket->connectToServer("/tmp/doro_socket");
        });
    });

    // 2. 初始连接
    m_socket->connectToServer("/tmp/doro_socket");
    if (!m_socket->waitForConnected(1000)) {
        qDebug() << "C 端未启动，连接失败，将在后台持续重试！";
    }

    // 3. 一旦连接成功，主动把本地保存的配置发过去
    connect(m_socket, &QLocalSocket::connected, this, [this]() {
        qDebug() << "Socket 已连接，自动同步配置到 C 端...";
        QSettings s("VoiceTerminal", "Frontend");
        QString k1 = s.value("baidu/key").toString();
        QString k2 = s.value("baidu/secret").toString();
        QString k3 = s.value("zhipu/key").toString();

        // 防呆：如果用户在 Qt 端从来没填过（全是空），就不发过去，以免覆盖 C 端默认的密钥
        if (!k1.isEmpty() || !k2.isEmpty() || !k3.isEmpty()) {
            setConfig(k1, k2, k3);
        }
    });

    // 4. 接收 C 端数据
    connect(m_socket, &QLocalSocket::readyRead, this, [this]() {
        QByteArray data = m_socket->readAll();
        QString text = QString::fromUtf8(data);
        parseMessage(text);
    });
}

void RealBackend::parseMessage(const QString &msg) {
    // 1. 状态解析
    if (msg.contains("STATE:RECORDING")) {
        emit stateChanged(VoiceState::Listening);
        LogManager::instance()->log("STATE", "Recording started");
    }
    else if (msg.contains("STATE:THINKING")) {
        emit stateChanged(VoiceState::Thinking);
        LogManager::instance()->log("STATE", "Thinking...");
    }
    else if (msg.contains("STATE:SPEAKING")) {
        emit stateChanged(VoiceState::Speaking);
        LogManager::instance()->log("STATE", "Speaking...");
    }
    else if (msg.contains("STATE:IDLE")) {
        emit stateChanged(VoiceState::Idle);
        LogManager::instance()->log("STATE", "Back to Idle");
    }

    // 2. 内容解析
    if (msg.startsWith("USER:")) {
        QString text = msg.mid(5).trimmed();
        emit asrFinished(text);
        LogManager::instance()->log("ASR", "User: " + text);
    }
    if (msg.startsWith("DORO:")) {
        QString text = msg.mid(5).trimmed();
        emit llmFinished(text);
        LogManager::instance()->log("LLM", "Doro: " + text);
    }

    // 3. 错误解析
    if (msg.startsWith("ERROR:")) {
        QString err = msg.mid(6).trimmed();
        LogManager::instance()->log("ERR", "Backend Error: " + err);
    }
}

void RealBackend::startWake() {
    // 1. 防呆：如果已经启动了，就不重复拉起了
    if (m_cProcess) {
        LogManager::instance()->log("SYS", "C backend is already running.");
        return;
    }

    // 2. 创建 QProcess 对象
    m_cProcess = new QProcess(this);

    // 3. 获取 Qt 程序所在的目录
    QString appDir = QCoreApplication::applicationDirPath();
    QString cBackendPath = appDir + "/voice_app";

    // 4. 设置工作目录和环境变量（确保能加载动态库）
    m_cProcess->setWorkingDirectory(appDir);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LD_LIBRARY_PATH", appDir + "/lib:" + appDir + "/lib/lib:" + env.value("LD_LIBRARY_PATH"));
    m_cProcess->setProcessEnvironment(env);

    // 5. 捕获 C 程序的 printf 输出并打印到 Log 页面
    connect(m_cProcess, &QProcess::readyReadStandardOutput, this, [this]() {
        QString out = QString::fromUtf8(m_cProcess->readAllStandardOutput());
        if (!out.trimmed().isEmpty()) {
            LogManager::instance()->log("C_LOG", out.trimmed());
        }
    });

    // 6. 捕获 C 程序的报错输出
    connect(m_cProcess, &QProcess::readyReadStandardError, this, [this]() {
        QString err = QString::fromUtf8(m_cProcess->readAllStandardError());
        if (!err.trimmed().isEmpty()) {
            LogManager::instance()->log("C_ERR", err.trimmed());
        }
    });

    // 7. C 程序退出时自动清理指针
    connect(m_cProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        Q_UNUSED(exitStatus);
        LogManager::instance()->log("SYS", QString("C backend exited with code: %1").arg(exitCode));
        m_cProcess->deleteLater();
        m_cProcess = nullptr;
    });

    // 8. 启动程序
    m_cProcess->start(cBackendPath);

    // 9. 检查是否启动成功
    if (m_cProcess->waitForStarted(1000)) {
        LogManager::instance()->log("SYS", "C backend started successfully.");
    } else {
        LogManager::instance()->log("ERR", QString("Failed to start C backend: %1").arg(m_cProcess->errorString()));
        m_cProcess->deleteLater();
        m_cProcess = nullptr;
    }
}

void RealBackend::stopWake() {
    if (!m_cProcess) {
        LogManager::instance()->log("SYS", "C backend is not running.");
        return;
    }

    LogManager::instance()->log("SYS", "Stopping C backend...");

    // 尝试正常退出
    m_cProcess->terminate();

    // 如果 1 秒内没退，直接强杀
    if (!m_cProcess->waitForFinished(1000)) {
        LogManager::instance()->log("SYS", "Force killing C backend...");
        m_cProcess->kill();
    }
    // 清理工作由上面的 finished 信号自动完成，无需手动置空
}

void RealBackend::startRecord() {
    if (m_socket->state() != QLocalSocket::ConnectedState) {
        m_socket->connectToServer("/tmp/doro_socket");
        if (!m_socket->waitForConnected(1000)) {
            qDebug() << "无法连接 C 端，无法录音！";
            return;
        }
    }
    m_socket->write("START\n");
    m_socket->flush();
    LogManager::instance()->log("ACTION", "Sent START command to C backend");
}

void RealBackend::stopRecord() {
    if (m_socket->state() == QLocalSocket::ConnectedState) {
        m_socket->write("STOP_RECORD\n");
        m_socket->flush();
        qDebug() << "Sent STOP_RECORD to C backend";
    }
}

void RealBackend::sendAsr(const QByteArray &audioData) {
    Q_UNUSED(audioData);
    if (m_socket->state() == QLocalSocket::ConnectedState) {
        m_socket->write("ASR_TEST\n");
        m_socket->flush();
        qDebug() << "Sent ASR_TEST to C backend";
    }
}

void RealBackend::sendLlm(const QString &text) {
    if (m_socket->state() == QLocalSocket::ConnectedState) {
        QByteArray data = QString("LLM:%1\n").arg(text.trimmed()).toUtf8();
        m_socket->write(data);
        m_socket->flush(); // 强制把缓冲区的数据推给 C 端
        m_socket->waitForBytesWritten(1000); // 等 1 秒确保发完
        qDebug() << "Sent LLM test:" << text;
    }
}

void RealBackend::sendTts(const QString &text) {
    if (m_socket->state() == QLocalSocket::ConnectedState) {
        QThread::msleep(200);
        QByteArray data = QString("TTS:%1\n").arg(text.trimmed()).toUtf8();
        m_socket->write(data);
        m_socket->flush();
        qDebug() << "Sent TTS test:" << text;
    }
}
void RealBackend::setConfig(const QString &baiduKey, const QString &baiduSecret, const QString &zhipuKey) {
    if (m_socket->state() == QLocalSocket::ConnectedState) {
        QString msg = QString("CONFIG:%1|%2|%3\n").arg(baiduKey, baiduSecret, zhipuKey);
        m_socket->write(msg.toUtf8());
        m_socket->flush();
        qDebug() << "已向 C 端发送最新密钥配置";
    } else {
        qDebug() << "Socket 未连接，配置发送失败";
    }
}
