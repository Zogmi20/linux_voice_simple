#include "mainwindow.h"
#include "LogManager.h"
#include "WifiManager.h"

#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <QTextEdit>
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>
#include <QFormLayout>
#include <QListWidget>
#include <QSettings>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QScrollBar>
#include <QTimer>
#include <QPainter>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QFont>
#include <QPixmap>
#include <QPalette>
#include <QBrush>
#include <QSharedPointer>
#include <QRandomGenerator>
#include <QDebug>

#include <QApplication>
#include <QKeyEvent>
#include <QGridLayout>
#include <QClipboard>

class VirtualKeyboard : public QWidget {
public:
    explicit VirtualKeyboard(QWidget *parent = nullptr) : QWidget(parent) {
        setStyleSheet("QWidget { background-color: #1b1d21; border-top: 1px solid #2a2d34; }"
                      "QPushButton { background-color: #2a2d34; color: #fff; border: 1px solid #34383f; border-radius: 4px; font-size: 15px; font-weight: bold; }"
                      "QPushButton:pressed { background-color: #2f6bff; }");
        setFixedHeight(260);
        setFocusPolicy(Qt::NoFocus);

        auto *mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(8, 8, 8, 8);
        mainLayout->setSpacing(6);

        auto *gridLayout = new QGridLayout;
        gridLayout->setSpacing(6);

        QStringList keys = {
            "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "Back",
            "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "@", "Clear",
            "a", "s", "d", "f", "g", "h", "j", "k", "l", ".", "_", "Paste",
            "Caps", "z", "x", "c", "v", "b", "n", "m", ",", "?", "Done"
        };

        int row = 0, col = 0;
        for (const QString &k : keys) {
            auto *btn = new QPushButton(k);
            btn->setFocusPolicy(Qt::NoFocus);
            btn->setMinimumHeight(42);
            btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

            if (k == "Back" || k == "Clear" || k == "Done" || k == "Caps" || k == "Paste") {
                btn->setStyleSheet("background-color: #34383f; color: #ff6b6b;");
            }

            if (k == "Caps") {
                btn->setCheckable(true);
                connect(btn, &QPushButton::toggled, this, [this](bool checked) { m_upperCase = checked; });
            }

            connect(btn, &QPushButton::clicked, this, [this, k]() {
                if (!m_target) return;

                if (k == "Back") {
                    QKeyEvent event(QEvent::KeyPress, Qt::Key_Backspace, Qt::NoModifier);
                    QApplication::sendEvent(m_target, &event);
                } else if (k == "Clear") {
                    if (QLineEdit *le = qobject_cast<QLineEdit*>(m_target)) le->clear();
                    else if (QTextEdit *te = qobject_cast<QTextEdit*>(m_target)) te->clear();
                    else if (QPlainTextEdit *pte = qobject_cast<QPlainTextEdit*>(m_target)) pte->clear();
                } else if (k == "Done") {
                    hide();
                    m_target = nullptr;
                } else if (k == "Paste") {
                    QString clipText = QApplication::clipboard()->text();
                    if (!clipText.isEmpty()) {
                        if (QLineEdit *le = qobject_cast<QLineEdit*>(m_target)) le->insert(clipText);
                        else if (QTextEdit *te = qobject_cast<QTextEdit*>(m_target)) te->insertPlainText(clipText);
                        else if (QPlainTextEdit *pte = qobject_cast<QPlainTextEdit*>(m_target)) pte->insertPlainText(clipText);
                    }
                } else if (k == "Caps") {
                } else {
                    QString ch = k;
                    if (k.length() == 1 && k[0].isLetter()) {
                        ch = m_upperCase ? k.toUpper() : k.toLower();
                    }
                    if (QLineEdit *le = qobject_cast<QLineEdit*>(m_target)) le->insert(ch);
                    else if (QTextEdit *te = qobject_cast<QTextEdit*>(m_target)) te->insertPlainText(ch);
                    else if (QPlainTextEdit *pte = qobject_cast<QPlainTextEdit*>(m_target)) pte->insertPlainText(ch);
                }
            });
            gridLayout->addWidget(btn, row, col);
            col++;
            if (col >= 12) { col = 0; row++; }
        }

        auto *spaceBtn = new QPushButton("Space");
        spaceBtn->setFocusPolicy(Qt::NoFocus);
        spaceBtn->setMinimumHeight(42);
        spaceBtn->setStyleSheet("background-color: #34383f; color: #fff;");
        connect(spaceBtn, &QPushButton::clicked, this, [this]{
            if (!m_target) return;
            if (QLineEdit *le = qobject_cast<QLineEdit*>(m_target)) le->insert(" ");
            else if (QTextEdit *te = qobject_cast<QTextEdit*>(m_target)) te->insertPlainText(" ");
            else if (QPlainTextEdit *pte = qobject_cast<QPlainTextEdit*>(m_target)) pte->insertPlainText(" ");
        });

        mainLayout->addLayout(gridLayout);
        mainLayout->addWidget(spaceBtn);
        hide();
    }

    void showFor(QWidget *target) {
        if (!target) return;
        m_target = target;
        QWidget *p = parentWidget();
        if (!p) return;
        int y = qMax(0, p->height() - 260);
        setGeometry(0, y, p->width(), 260);
        show();
        raise();
    }

protected:
    void resizeEvent(QResizeEvent *event) override {
        QWidget::resizeEvent(event);
        if (isVisible()) {
            QWidget *p = parentWidget();
            if (p) {
                int y = qMax(0, p->height() - 260);
                setGeometry(0, y, p->width(), 260);
            }
        }
    }

private:
    QWidget *m_target = nullptr;
    bool m_upperCase = false;
};

// --- Filter for clicking ---
class LineEditClickFilter : public QObject {
public:
    LineEditClickFilter(VirtualKeyboard *kb, QObject *parent = nullptr) : QObject(parent), m_kb(kb) {}
    bool eventFilter(QObject *obj, QEvent *event) override {
        // 拦截鼠标左键按下事件
        if (event->type() == QEvent::MouseButtonPress) {
            if (qobject_cast<QLineEdit*>(obj) || qobject_cast<QTextEdit*>(obj) || qobject_cast<QPlainTextEdit*>(obj)) {
                m_kb->showFor(qobject_cast<QWidget*>(obj));
            }
        }
        return QObject::eventFilter(obj, event);
    }
private:
    VirtualKeyboard *m_kb;
};

// 递归给所有输入框安装事件过滤器
void bindInputClick(QWidget *root, VirtualKeyboard *kb) {
    if (!root || !kb) return;

    // 如果是输入框，给它安装过滤器
    if (qobject_cast<QLineEdit*>(root) || qobject_cast<QTextEdit*>(root) || qobject_cast<QPlainTextEdit*>(root)) {
        auto *filter = new LineEditClickFilter(kb, root);
        root->installEventFilter(filter);
    }

    // 递归子控件
    for (auto *child : root->findChildren<QWidget*>()) {
        bindInputClick(child, kb);
    }
}

class StandbyPage : public QWidget {
public:
    explicit StandbyPage(std::function<void()> onEnter, QWidget *parent = nullptr)
        : QWidget(parent), m_onEnter(std::move(onEnter)) {
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setAttribute(Qt::WA_OpaquePaintEvent);
        m_pix.load(":/image/doro.jpg");

        auto *layout = new QVBoxLayout(this);
        layout->setAlignment(Qt::AlignCenter);
        layout->setContentsMargins(0, 0, 0, 0);

        m_timeLabel = new QLabel(QDateTime::currentDateTime().toString("HH:mm"), this);
        m_timeLabel->setAlignment(Qt::AlignCenter);
        m_timeLabel->setStyleSheet(
            "background: transparent; border: none;"
            "font-size: 160px; font-weight: bold; color: #ffffff;"
            "font-family: 'Segoe UI', Arial;");
        layout->addWidget(m_timeLabel);

        auto *timer = new QTimer(this);
        QObject::connect(timer, &QTimer::timeout, this, [this]{
            m_timeLabel->setText(QDateTime::currentDateTime().toString("HH:mm"));
        });
        timer->start(1000);

        layout->addSpacing(60);

        auto *hint = new QLabel("Click anywhere to enter", this);
        hint->setAlignment(Qt::AlignCenter);
        hint->setStyleSheet(
            "background: transparent; border: none;"
            "font-size: 24px; color: #ffffff; font-weight: bold;");
        layout->addWidget(hint);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        if (!m_pix.isNull()) {
            QPixmap scaled = m_pix.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                          Qt::SmoothTransformation);
            int x = (scaled.width()  - width())  / 2;
            int y = (scaled.height() - height()) / 2;
            p.drawPixmap(0, 0, scaled, x, y, width(), height());
        } else {
            p.fillRect(rect(), QColor("#1b1d21"));
        }
    }

    void mouseReleaseEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton && m_onEnter) m_onEnter();
    }

private:
    std::function<void()> m_onEnter;
    QPixmap m_pix;
    QLabel *m_timeLabel = nullptr;
};

namespace {
class RecordProgress : public QWidget {
public:
    explicit RecordProgress(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedHeight(30);
        m_timer = new QTimer(this);
        m_timer->setInterval(120);
        connect(m_timer, &QTimer::timeout, this, [this]{ m_tick++; update(); });
    }
    void start() { m_running = true; m_tick = 0; m_timer->start(); }
    void stop()  { m_running = false; m_timer->stop(); update(); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const int n = width() / 12;
        const int maxH = height() - 8;
        for (int i = 0; i < n; ++i) {
            int h = m_running
                ? 6 + QRandomGenerator::global()->bounded(qMax(1, maxH))
                : 4;
            QRect r(i * 12 + 4, (height() - h) / 2, 6, h);
            p.setBrush(QColor(m_running ? "#2f6bff" : "#34383f"));
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(r, 3, 3);
        }
    }
private:
    QTimer *m_timer = nullptr;
    int m_tick = 0;
    bool m_running = false;
};
}

QWidget* buildStandbyPage(std::function<void()> onEnter) {
    return new StandbyPage(std::move(onEnter));
}

QWidget* buildChatPage(IBackend *backend) {
    auto *page = new QWidget;
    page->setStyleSheet("background: transparent;");
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 12, 16, 12);

    auto *top = new QHBoxLayout;
    auto *dot = new QLabel("●");
    dot->setStyleSheet("color:#39d353; font-size:24px; background: transparent;");
    auto *stateLabel = new QLabel("Idle");
    stateLabel->setStyleSheet("font-weight:bold; font-size: 20px; background: transparent;");
    auto *timeLabel = new QLabel;
    timeLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #aaaaaa; background: transparent;");

    top->addWidget(dot);
    top->addWidget(stateLabel);
    top->addStretch();
    top->addWidget(timeLabel);
    root->addLayout(top);

    auto *timer = new QTimer(page);
    QObject::connect(timer, &QTimer::timeout, page, [timeLabel]{
        timeLabel->setText(QDateTime::currentDateTime().toString("HH:mm"));
    });
    timer->start(1000);
    timeLabel->setText(QDateTime::currentDateTime().toString("HH:mm"));

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet("QScrollArea { border: none; background: transparent; }");
    auto *container = new QWidget;
    container->setStyleSheet("background: transparent;");
    auto *bubbleLayout = new QVBoxLayout(container);
    bubbleLayout->addStretch();
    scroll->setWidget(container);
    root->addWidget(scroll, 1);

    auto addBubble = [bubbleLayout, scroll](bool user, const QString &text) {
        auto *b = new QLabel(text);
        b->setWordWrap(true);
        b->setMaximumWidth(650);
        b->setStyleSheet(QString("background:%1; color:white; padding:15px; border-radius:12px; font-size: 20px;")
                         .arg(user ? "#2f6bff" : "#2a2d34"));
        auto *row = new QHBoxLayout;
        if (user) { row->addStretch(); row->addWidget(b); }
        else      { row->addWidget(b); row->addStretch(); }
        bubbleLayout->insertLayout(bubbleLayout->count() - 1, row);
        QTimer::singleShot(0, scroll, [scroll]{
            scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
        });
    };

    auto *wave = new RecordProgress(page);
    root->addWidget(wave);

    addBubble(false, "Hello! I am Doro. Click 'Record' to talk to me.");

    auto *btns = new QHBoxLayout;
    btns->setSpacing(20);
    auto *b1 = new QPushButton("Start Wake");
    auto *b2 = new QPushButton("Stop Wake");
    auto *b3 = new QPushButton("Record");
    auto *b4 = new QPushButton("Stop Record");
    b1->setObjectName("primaryBtn");

    const QList<QPushButton*> btnList = {b1, b2, b3, b4};
    for (auto *b : btnList) b->setMinimumSize(130, 70);

    btns->addWidget(b1);
    btns->addWidget(b2);
    btns->addWidget(b3);
    btns->addWidget(b4);
    root->addLayout(btns);

    QObject::connect(b1, &QPushButton::clicked, page, [=]() {
        LogManager::instance()->log("ACTION", "User clicked: Start Wake");
        backend->startWake();
    });
    QObject::connect(b2, &QPushButton::clicked, page, [=]() {
        LogManager::instance()->log("ACTION", "User clicked: Stop Wake");
        backend->stopWake();
    });
    QObject::connect(b3, &QPushButton::clicked, page, [=]() {
        LogManager::instance()->log("ACTION", "User clicked: Start Record");
        backend->startRecord();
    });
    QObject::connect(b4, &QPushButton::clicked, page, [=]() {
        LogManager::instance()->log("ACTION", "User clicked: Stop Record");
        backend->stopRecord();
    });
    QObject::connect(backend, &IBackend::asrFinished, page, [addBubble](const QString &t){ addBubble(true, t); });
    QObject::connect(backend, &IBackend::llmFinished, page, [addBubble](const QString &t){ addBubble(false, t); });
    QObject::connect(backend, &IBackend::stateChanged, page, [dot, stateLabel, wave](VoiceState s){
        QString name;
        QString c;
        switch (s) {
        case VoiceState::Idle:        name = "Idle";        c = "#39d353"; break;
        case VoiceState::Waking:      name = "Waking";      c = "#2f6bff"; break;
        case VoiceState::Listening:   name = "Listening";   c = "#2f6bff"; break;
        case VoiceState::Recognizing: name = "Recognizing"; c = "#f0b429"; break;
        case VoiceState::Thinking:    name = "Thinking";    c = "#f0b429"; break;
        case VoiceState::Speaking:    name = "Speaking";    c = "#a855f7"; break;
        case VoiceState::Error:       name = "Error";       c = "#e5484d"; break;
        }
        stateLabel->setText(name);
        dot->setStyleSheet(QString("color:%1; font-size:24px; background: transparent;").arg(c));
        if (s == VoiceState::Listening || s == VoiceState::Waking) wave->start();
        else wave->stop();
    });
    return page;
}

QWidget* buildNetPage(IBackend *backend) {
    auto *page = new QWidget;
    page->setStyleSheet("background: transparent;");
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(15);

    auto *label = new QLabel("Input text to test LLM / TTS:");
    label->setStyleSheet("font-size: 18px; font-weight: bold; color: #e6e6e6; background: transparent;");
    root->addWidget(label);

    auto *input = new QLineEdit(page);
    input->setFixedHeight(60);
    input->setPlaceholderText("Type here...");
    input->setStyleSheet("font-size: 18px; background-color: #14161a; color: #ffffff; border: 1px solid #2a2d34; padding: 5px;");
    root->addWidget(input);

    auto *btnLayout = new QHBoxLayout;
    btnLayout->setSpacing(15);

    auto *bLlm = new QPushButton("Call LLM", page);
    auto *bTts = new QPushButton("Call TTS", page);
    bLlm->setMinimumSize(120, 50);
    bTts->setMinimumSize(120, 50);
    bLlm->setStyleSheet("background-color: #2f6bff; color: white; font-size: 16px; border-radius: 6px;");
    bTts->setStyleSheet("background-color: #2f6bff; color: white; font-size: 16px; border-radius: 6px;");

    btnLayout->addWidget(bLlm);
    btnLayout->addWidget(bTts);
    btnLayout->addStretch();
    root->addLayout(btnLayout);

    auto *out = new QPlainTextEdit(page);
    out->setReadOnly(true);
    out->setStyleSheet("font-size: 14px; background-color: #14161a; color: #a8ff60; border: 1px solid #2a2d34;");
    out->setMinimumHeight(150);
    root->addWidget(out, 1);

    QObject::connect(bLlm, &QPushButton::clicked, page, [=]() {
        out->appendPlainText("[INFO] Calling LLM...");
        QString text = input->text();
        LogManager::instance()->log("TEST", "Net Debug Call LLM: " + text);
        if (backend) backend->sendLlm(text);
    });

    QObject::connect(bTts, &QPushButton::clicked, page, [=]() {
        QString text = input->text().trimmed();
        if (text.isEmpty()) {
            out->appendPlainText("[WARN] Input is empty!");
            return;
        }
        out->appendPlainText("[INFO] Calling TTS: " + text);
        LogManager::instance()->log("TEST", "Net Debug Call TTS: " + text);
        qDebug() << "【Qt】ready to send TTS，text is:" << text;
        if (backend) backend->sendTts(text);
    });
    QObject::connect(backend, &IBackend::llmFinished, page, [=](const QString &r) {
        out->appendPlainText("[REPLY] " + r);
    });
    QObject::connect(backend, &IBackend::rawNetLog, page,
                     [=](const QString &m, const QString &u, int c, const QString &b){
        out->appendPlainText(QString("[NET] %1 -> %2\n%3").arg(m, u).arg(c).arg(b));
    });

    return page;
}

QWidget* buildLogPage() {
    auto *page = new QWidget;
    page->setStyleSheet("background: transparent;");
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 12, 16, 12);

    auto *top = new QHBoxLayout;
    auto *filter = new QComboBox;
    filter->addItems({"All", "Error", "Network", "State"});
    auto *btnSave = new QPushButton("Save to File");
    top->addWidget(filter);
    top->addStretch();
    top->addWidget(btnSave);
    root->addLayout(top);

    auto *view = new QTextBrowser;
    view->setStyleSheet("background-color: #14161a; color: #e6e6e6; border: 1px solid #2a2d34;");
    root->addWidget(view, 1);

    struct LogEntry {
        QString tag;
        QString msg;
        QString ts;
    };
    auto all = QSharedPointer<QList<LogEntry>>::create();

    auto matches = [](const QString &f, const LogEntry &e) -> bool {
        if (f == "All") return true;
        if (f == "Error")   return e.tag == "ERR";
        if (f == "Network") return e.tag == "ASR" || e.tag == "LLM" || e.tag == "TTS";
        if (f == "State")   return e.tag == "STATE";
        return false;
    };

    auto format = [](const LogEntry &e) -> QString {
        return QString("%1 [%2] %3").arg(e.ts, e.tag, e.msg);
    };

    auto refresh = [view, all, filter, matches, format]{
        QStringList lines;
        const QString f = filter->currentText();
        for (const auto &e : *all) {
            if (matches(f, e)) lines << format(e);
        }
        view->setPlainText(lines.join("\n"));
        QTextCursor cur = view->textCursor();
        cur.movePosition(QTextCursor::End);
        view->setTextCursor(cur);
    };

    QObject::connect(LogManager::instance(), &LogManager::newLog, page,
                     [all, refresh](const QString &tag, const QString &msg, const QString &ts){
        all->append({tag, msg, ts});
        refresh();
    });

    QObject::connect(filter, &QComboBox::currentTextChanged, page,
                     [refresh](const QString &){ refresh(); });

    QObject::connect(btnSave, &QPushButton::clicked, page, [view]{
        QString fn = QFileDialog::getSaveFileName(nullptr, "Save Log", "app.log", "*.log");
        if (fn.isEmpty()) return;
        QFile f(fn);
        if (!f.open(QIODevice::WriteOnly)) return;
        QTextStream(&f) << view->toPlainText();
    });

    return page;
}

QWidget* buildSettingsPage(IBackend *backend) {
    auto *page = new QWidget;
    page->setStyleSheet("background: transparent;");
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(20, 20, 20, 20);

    auto *centerLayout = new QHBoxLayout;
    centerLayout->addStretch();

    auto *formWidget = new QWidget;
    formWidget->setStyleSheet("background: transparent;");
    auto *form = new QFormLayout(formWidget);
    form->setSpacing(15);
    formWidget->setMaximumWidth(500);

    auto *k1 = new QLineEdit; k1->setEchoMode(QLineEdit::Password);
    auto *k2 = new QLineEdit; k2->setEchoMode(QLineEdit::Password);
    auto *k3 = new QLineEdit; k3->setEchoMode(QLineEdit::Password);
    auto *to = new QSpinBox; to->setRange(1000, 30000); to->setSuffix(" ms");
    auto *th = new QSpinBox; th->setRange(1, 100);      th->setSuffix(" %");
    form->addRow("Baidu API Key", k1);
    form->addRow("Baidu Secret",  k2);
    form->addRow("zhipu Key",  k3);
    form->addRow("Net Timeout",   to);
    form->addRow("Wake Threshold", th);

    auto *btn = new QPushButton("Save Settings");
    btn->setObjectName("primaryBtn");
    btn->setMinimumHeight(50);
    form->addRow(btn);

    centerLayout->addWidget(formWidget);
    centerLayout->addStretch();
    root->addLayout(centerLayout);

    QSettings s("VoiceTerminal", "Frontend");
    k1->setText(s.value("baidu/key").toString());
    k2->setText(s.value("baidu/secret").toString());
    k3->setText(s.value("zhipu/key").toString());
    to->setValue(s.value("net/timeout", 8000).toInt());
    th->setValue(s.value("wake/threshold", 60).toInt());

    QObject::connect(btn, &QPushButton::clicked, page, [=]{
        QSettings s("VoiceTerminal", "Frontend");
        if (backend) {
            backend->setConfig(k1->text(), k2->text(), k3->text());
        }
        LogManager::instance()->log("CONFIG", "Settings saved");
    });

    return page;
}

QWidget* buildWifiPage(WifiManager *mgr) {
    auto *page = new QWidget;
    page->setStyleSheet("background: transparent;");
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(12);

    auto *status = new QLabel("WiFi Disconnected");
    status->setStyleSheet("font-weight:bold; font-size: 20px; color: #e6e6e6; background: transparent;");
    root->addWidget(status);

    auto *btnScan = new QPushButton("Scan WiFi");
    btnScan->setObjectName("primaryBtn");
    btnScan->setMinimumHeight(50);
    root->addWidget(btnScan);

    auto *list = new QListWidget;
    list->setStyleSheet("background-color: #14161a; color: #e6e6e6; border: 1px solid #2a2d34;");
    root->addWidget(list, 1);

    auto *bottom = new QHBoxLayout;
    auto *pwd = new QLineEdit;
    pwd->setEchoMode(QLineEdit::Password);
    pwd->setPlaceholderText("Password (leave blank if open)");
    pwd->setStyleSheet("background-color: #14161a; color: #ffffff; border: 1px solid #2a2d34;");
    auto *btnConn = new QPushButton("Connect");
    btnConn->setObjectName("primaryBtn");
    btnConn->setMinimumHeight(50);
    bottom->addWidget(pwd, 1);
    bottom->addWidget(btnConn);
    root->addLayout(bottom);

    QSettings s("VoiceTerminal", "WifiCfg");
    pwd->setText(s.value("wifi/last_password").toString());

    auto selected = QSharedPointer<QString>::create();

    QObject::connect(btnScan, &QPushButton::clicked, mgr, &WifiManager::scan);
    QObject::connect(mgr, &WifiManager::apListUpdated, page, [list](const QList<WifiAp> &aps){
        list->clear();
        for (const auto &ap : aps) {
            auto *it = new QListWidgetItem(
                QString("%1 %2   [%3%]").arg(ap.secured ? "*" : "-", ap.ssid).arg(ap.signal));
            it->setData(Qt::UserRole, ap.ssid);
            list->addItem(it);
        }
    });
    QObject::connect(list, &QListWidget::itemClicked, page, [selected](QListWidgetItem *it){
        *selected = it->data(Qt::UserRole).toString();
    });
    QObject::connect(btnConn, &QPushButton::clicked, page, [mgr, selected, pwd]{
        if (selected->isEmpty()) return;
        QString pass = pwd->text();
        QSettings s("VoiceTerminal", "WifiCfg");
        s.setValue("wifi/last_password", pass);
        mgr->connectToAp(*selected, pass);
    });
    QObject::connect(mgr, &WifiManager::connectResult, page,
                     [status](bool, const QString &msg){ status->setText(msg); });
    QObject::connect(mgr, &WifiManager::statusChanged, page,
                     [status](bool conn, const QString &ssid, const QString &ip){
        status->setText(conn ? QString("Connected: %1  IP: %2").arg(ssid, ip) : "WiFi Disconnected");
    });

    return page;
}

// ================= MainWindow =================
MainWindow::MainWindow(IBackend *backend, QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Voice Assistant Terminal v0.1");
    resize(1024, 600);
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    auto *central = new QWidget;
    central->setStyleSheet("background-color: #1b1d21;");
    m_centralRoot = central;
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *navBar = new QWidget;
    navBar->setObjectName("navBar");
    navBar->setStyleSheet("background-color: #14161a;");
    // ✅ 关键修改 1：在添加到布局之前，先把它隐藏起来
    navBar->hide();

    auto *nav = new QHBoxLayout(navBar);
    nav->setContentsMargins(16, 10, 16, 10);
    nav->setSpacing(15);

    auto *title = new QLabel("Voice Terminal");
    title->setObjectName("appTitle");
    title->setStyleSheet("font-size: 24px; font-weight: bold; color: #2f6bff; background: transparent;");
    nav->addWidget(title);
    nav->addSpacing(30);

    const QStringList names = {"Chat", "Net Debug", "Log", "Settings", "WiFi"};
    for (int i = 0; i < names.size(); ++i) {
        auto *b = new QPushButton(names[i]);
        b->setCheckable(true);
        b->setAutoExclusive(true);
        b->setObjectName("navBtn");
        b->setMinimumWidth(80);
        b->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Fixed);
        nav->addWidget(b);
        m_navs.append(b);
        const int pageIndex = i + 1;
        connect(b, &QPushButton::clicked, this, [this, pageIndex]{
            switchPage(pageIndex);
        });
    }
    nav->addStretch();

    auto *btnLock = new QPushButton("Lock");
    btnLock->setObjectName("navBtn");
    btnLock->setMinimumSize(120, 70);
    nav->addWidget(btnLock);

    // ✅ 关键修改 2：Lock 按钮只负责切页，不手动 hide
    connect(btnLock, &QPushButton::clicked, this, [this]{
        switchPage(0);
    });

    // 此时 navBar 已经是隐藏状态，加到布局里不会闪
    root->addWidget(navBar);

    // 键盘父对象设为 centralWidget
    m_globalKb = new VirtualKeyboard(m_centralRoot);
    m_kbFilter = new LineEditClickFilter(m_globalKb, this);
    this->installEventFilter(m_kbFilter);

    m_stack = new QStackedWidget;
    m_stack->setStyleSheet("QStackedWidget { background: transparent; border: none; }");
    // ✅ 关键修改 3：待机页回调里只负责切页，不手动 show
    m_stack->addWidget(buildStandbyPage([this]{
        switchPage(1);
    }));
    m_stack->addWidget(buildChatPage(backend));
    m_stack->addWidget(buildNetPage(backend));
    m_stack->addWidget(buildLogPage());
    m_stack->addWidget(buildSettingsPage(backend));
    m_stack->addWidget(buildWifiPage(new WifiManager(this)));

    root->addWidget(m_stack, 1);
    setCentralWidget(central);

    for (auto *b : m_navs) b->setChecked(false);
    m_stack->setCurrentIndex(0);

    for(int i = 0; i < m_stack->count(); i++) {
        auto *page = m_stack->widget(i);
        bindInputClick(page, m_globalKb);
    }
    m_globalKb->raise();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_globalKb && m_globalKb->isVisible())
    {
        QWidget *p = m_globalKb->parentWidget();
        if (p) {
            int y = qMax(0, p->height() - 260);
            m_globalKb->setGeometry(0, y, p->width(), 260);
        }
    }
}
void MainWindow::switchPage(int idx) {
    if (idx < 0 || idx >= m_stack->count()) return;

    if (m_globalKb) m_globalKb->hide();

    // ✅ 根据索引统一控制导航栏的显示和隐藏
    auto *navBar = findChild<QWidget*>("navBar");
    if (navBar) {
        if (idx == 0) {
            navBar->hide(); // 返回首页，隐藏
            for (auto *b : m_navs) b->setChecked(false);
        } else {
            navBar->show(); // 进其他页面，显示
            for (int i = 0; i < m_navs.size(); ++i) {
                m_navs[i]->setChecked(i == (idx - 1));
            }
        }
    }

    m_stack->setCurrentIndex(idx);

    // 强制刷新布局
    if (layout()) {
        layout()->activate();
    }
}
