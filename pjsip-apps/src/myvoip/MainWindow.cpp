#include "MainWindow.h"

#include "CallHistory.h"
#include "IncomingCallDialog.h"
#include "NetworkStatusDialog.h"
#include "RingTone.h"
#include "VideoHost.h"
#include "VoiPEngine.h"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QTextStream>
#include <QFile>
#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSize>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyle>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QString::fromUtf8(u8"MyVoip \u00B7 SIP \u89C6\u9891\u7535\u8BDD"));
    resize(1180, 760);
    setMinimumSize(980, 600);
    move(40, 30);

    m_engine = new VoiPEngine(this);
    m_networkStatus = new NetworkStatusDialog(this);

    auto *central = new QWidget(this);
    central->setObjectName(QString::fromUtf8(u8"Central"));
    setCentralWidget(central);

    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_headerBar = buildHeader();
    root->addWidget(m_headerBar);

    auto *body = new QHBoxLayout;
    body->setContentsMargins(12, 12, 12, 12);
    body->setSpacing(12);
    m_sideBar = buildSidebar();
    body->addWidget(m_sideBar, 0);
    body->addWidget(buildVideoArea(), 1);
    root->addLayout(body, 1);

    m_callBar = buildCallBar();
    root->addWidget(m_callBar);


    m_state = new QLabel(QString::fromUtf8(u8"\u5C31\u7EEA"), this);
    m_state->setTextFormat(Qt::PlainText);
    statusBar()->addWidget(m_state, 1);
    m_networkBtn = new QPushButton(tr("网络状况"), this);
    statusBar()->addPermanentWidget(m_networkBtn);
    connect(m_networkBtn, &QPushButton::clicked, this, [this]() {
        m_networkStatus->show();
        m_networkStatus->raise();
    });
    m_localAddress = new QLabel(this);
    m_localAddress->setTextFormat(Qt::PlainText);
    m_localAddress->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_localAddress->setToolTip(tr("本机 SIP 地址和实际 UDP 监听端口，可选中复制"));
    statusBar()->addPermanentWidget(m_localAddress);
    updateCallControls();

    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::onTick);

    connect(m_engine, &VoiPEngine::logLine, this, &MainWindow::appendLog, Qt::QueuedConnection);
    connect(m_engine, &VoiPEngine::registered, this, &MainWindow::onRegistered, Qt::QueuedConnection);
    connect(m_engine, &VoiPEngine::incomingCall, this, &MainWindow::onIncoming, Qt::QueuedConnection);
    connect(m_engine, &VoiPEngine::callState, this, &MainWindow::onCallState, Qt::QueuedConnection);
    connect(m_engine, &VoiPEngine::mediaActive, this, &MainWindow::onMediaActive, Qt::QueuedConnection);
    connect(m_engine, &VoiPEngine::callEnded, this, &MainWindow::onCallEnded, Qt::QueuedConnection);

    CallHistory::instance().load();
    refreshHistoryTable();

    QTimer::singleShot(150, this, &MainWindow::bootEngine);

}

MainWindow::~MainWindow()
{
    RingTone::stop();
}

/* ---------------- 界面搭建 ---------------- */

QWidget *MainWindow::buildHeader()
{
    auto *w = new QWidget(this);
    w->setObjectName(QString::fromUtf8(u8"Header"));

    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(16, 10, 16, 10);
    h->setSpacing(8);

    auto *logoBox = new QVBoxLayout;
    logoBox->setSpacing(0);
    auto *logo = new QLabel(QString::fromUtf8(u8"MyVoip"), w);
    logo->setObjectName(QString::fromUtf8(u8"Logo"));
    auto *sub = new QLabel(QString::fromUtf8(u8"PJSIP \u00B7 SIP \u89C6\u9891\u7535\u8BDD"), w);
    sub->setObjectName(QString::fromUtf8(u8"SubLogo"));
    logoBox->addWidget(logo);
    logoBox->addWidget(sub);
    h->addLayout(logoBox);
    h->addSpacing(20);

    auto addField = [&](const QString &label, QWidget *edit) {
        auto *l = new QLabel(label, w);
        l->setObjectName(QString::fromUtf8(u8"FieldLabel"));
        h->addWidget(l);
        h->addWidget(edit);
    };

    m_server = new QLineEdit(w);
    m_server->setPlaceholderText(QString::fromUtf8(u8"192.168.1.100\uFF08\u7559\u7A7A = \u70B9\u5BF9\u70B9\uFF09"));
    m_server->setMinimumWidth(120);

    m_user = new QLineEdit(w);
    m_user->setPlaceholderText(QString::fromUtf8(u8"alice"));
    m_user->setMinimumWidth(90);

    m_pass = new QLineEdit(w);
    m_pass->setPlaceholderText(QString::fromUtf8(u8"\u5BC6\u7801"));
    m_pass->setEchoMode(QLineEdit::Password);
    m_pass->setMinimumWidth(90);

    m_port = new QSpinBox(w);
    m_port->setRange(1024, 65535);
    m_port->setFixedWidth(80);
    m_port->setToolTip(QString::fromUtf8(u8"\u672C\u673A SIP \u76D1\u542C\u7AEF\u53E3\uFF1B\u540C\u673A\u8DD1\u4E24\u4E2A\u5B9E\u4F8B\u65F6\u7B2C\u4E8C\u4E2A\u6539\u6210 5081"));
    m_port->setValue(5060);
    m_port->hide();
    m_port->setValue(5060);

    addField(QString::fromUtf8(u8"\u670D\u52A1\u5668"), m_server);
    addField(QString::fromUtf8(u8"\u8D26\u53F7"), m_user);
    addField(QString::fromUtf8(u8"\u5BC6\u7801"), m_pass);

    m_regBtn = new QPushButton(QString::fromUtf8(u8"\u6CE8\u518C"), w);
    m_regBtn->setObjectName(QString::fromUtf8(u8"Primary"));
    m_regPill = new QLabel(QString::fromUtf8(u8"\u672A\u6CE8\u518C"), w);
    m_regPill->setObjectName(QString::fromUtf8(u8"Pill"));

    h->addWidget(m_regBtn);
    h->addWidget(m_regPill);
    h->addStretch(1);

    connect(m_regBtn, &QPushButton::clicked, this, &MainWindow::onRegisterClicked);
    return w;
}

QWidget *MainWindow::buildSidebar()
{
    auto *w = new QWidget(this);
    w->setFixedWidth(250);

    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(8);

    auto *tabs = new QTabWidget(w);

    /* 联系人 */
    auto *contactsPage = new QWidget(tabs);
    auto *cv = new QVBoxLayout(contactsPage);
    cv->setContentsMargins(8, 8, 8, 8);
    cv->setSpacing(8);

    m_contacts = new QListWidget(contactsPage);
    m_contacts->addItem(QString::fromUtf8(u8"sip:bob@127.0.0.1:5081"));
    m_contacts->addItem(QString::fromUtf8(u8"sip:alice@127.0.0.1:5080"));
    m_contacts->addItem(QString::fromUtf8(u8"sip:1001@192.168.1.100"));
    m_contacts->setToolTip(QString::fromUtf8(u8"\u53CC\u51FB\u5373\u53EF\u547C\u53EB"));
    cv->addWidget(m_contacts, 1);

    auto *crow = new QHBoxLayout;
    auto *addBtn = new QPushButton(QString::fromUtf8(u8"\u6DFB\u52A0"), contactsPage);
    auto *delBtn = new QPushButton(QString::fromUtf8(u8"\u5220\u9664"), contactsPage);
    crow->addWidget(addBtn);
    crow->addWidget(delBtn);
    cv->addLayout(crow);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::onRemoveContact);
    connect(m_contacts, &QListWidget::itemDoubleClicked,
            this, &MainWindow::onContactActivated);

    /* 通话记录 */
    auto *historyPage = new QWidget(tabs);
    auto *hv = new QVBoxLayout(historyPage);
    hv->setContentsMargins(8, 8, 8, 8);
    hv->setSpacing(8);

    m_historyTable = new QTableWidget(0, 4, historyPage);
    m_historyTable->setHorizontalHeaderLabels(
        QStringList() << QString::fromUtf8(u8"\u65F6\u95F4") << QString::fromUtf8(u8"\u65B9\u5411")
                      << QString::fromUtf8(u8"\u5BF9\u7AEF") << QString::fromUtf8(u8"\u65F6\u957F"));
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_historyTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_historyTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_historyTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_historyTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    hv->addWidget(m_historyTable, 1);

    auto *hrow = new QHBoxLayout;
    hrow->addStretch(1);
    auto *clearBtn = new QPushButton(QString::fromUtf8(u8"\u6E05\u7A7A\u8BB0\u5F55"), historyPage);
    hrow->addWidget(clearBtn);
    hv->addLayout(hrow);

    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::onClearHistory);


    /* 日志 */
    auto *logPage = new QWidget(tabs);
    auto *lv = new QVBoxLayout(logPage);
    lv->setContentsMargins(8, 8, 8, 8);
    m_logView = new QPlainTextEdit(logPage);
    m_logView->setObjectName(QString::fromUtf8(u8"Log"));
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(2000);
    lv->addWidget(m_logView);
    tabs->addTab(logPage, QString::fromUtf8(u8"日志"));

    tabs->addTab(contactsPage, QString::fromUtf8(u8"\u8054\u7CFB\u4EBA"));
    tabs->addTab(historyPage, QString::fromUtf8(u8"\u901A\u8BDD\u8BB0\u5F55"));

    v->addWidget(tabs, 1);
    return w;
}

QWidget *MainWindow::buildVideoArea()
{
    auto *w = new QWidget(this);
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(10);

    enum Layout { RemoteFirst, LocalFirst, SideBySide };
    auto *chooser = new QComboBox(w);
    chooser->addItems({tr("对方为主"), tr("自己为主"), tr("并排")});
    auto *label = new QLabel(tr("画面布局"), w);
    label->setBuddy(chooser);
    auto *controls = new QHBoxLayout;
    controls->addStretch();
    controls->addWidget(label);
    controls->addWidget(chooser);
    v->addLayout(controls);

    const auto makePane = [w](const QString &title, VideoHost *&host) {
        auto *pane = new QWidget(w);
        auto *column = new QVBoxLayout(pane);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(6);
        auto *caption = new QLabel(title, pane);
        column->addWidget(caption, 0, Qt::AlignHCenter);
        host = new VideoHost(pane);
        column->addWidget(host, 1);
        return pane;
    };
    auto *remotePane = makePane(tr("对方画面"), m_remote);
    auto *localPane = makePane(tr("我的画面"), m_local);
    auto *panes = new QHBoxLayout;
    panes->setSpacing(10);
    v->addLayout(panes, 1);

    const auto arrange = [panes, localPane, remotePane](int mode) {
        panes->removeWidget(remotePane);
        panes->removeWidget(localPane);
        QWidget *first = mode == LocalFirst ? localPane : remotePane;
        QWidget *second = mode == LocalFirst ? remotePane : localPane;
        panes->addWidget(first, mode == SideBySide ? 1 : 2);
        panes->addWidget(second, 1);
    };
    connect(chooser, QOverload<int>::of(&QComboBox::currentIndexChanged), this, arrange);
    arrange(RemoteFirst);

    return w;
}

QWidget *MainWindow::buildCallBar()
{
    auto *w = new QWidget(this);
    w->setObjectName(QString::fromUtf8(u8"CallBar"));

    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(14, 10, 16, 10);
    h->setSpacing(8);

    auto *l = new QLabel(QString::fromUtf8(u8"\u547C\u53EB"), w);
    l->setObjectName(QString::fromUtf8(u8"FieldLabel"));
    h->addWidget(l);

    m_uri = new QLineEdit(w);
    m_uri->setPlaceholderText(QString::fromUtf8(u8"sip:bob@192.168.1.101"));
    m_uri->setMinimumWidth(170);
    h->addWidget(m_uri, 1);

    m_callBtn = new QPushButton(tr("语音呼叫"), w);
    m_videoBtn = new QPushButton(tr("视频呼叫"), w);
    m_callBtn->setObjectName(QString::fromUtf8(u8"Primary"));
    m_hangBtn = new QPushButton(QString::fromUtf8(u8"\u6302\u65AD"), w);
    m_hangBtn->setObjectName(QString::fromUtf8(u8"Danger"));
    m_muteBtn = new QPushButton(QString::fromUtf8(u8"\u9759\u97F3"), w);
    m_muteBtn->setCheckable(true);

    h->addWidget(m_callBtn);
    h->addWidget(m_videoBtn);
    h->addWidget(m_hangBtn);
    h->addWidget(m_muteBtn);

    auto *rl = new QLabel(QString::fromUtf8(u8"\u5206\u8FA8\u7387"), w);
    rl->setObjectName(QString::fromUtf8(u8"FieldLabel"));
    h->addWidget(rl);

    m_resCombo = new QComboBox(w);
    m_resCombo->addItem(QString::fromUtf8(u8"\u81EA\u52A8"));
    m_resCombo->addItem(QString::fromUtf8(u8"320\u00D7240"));
    m_resCombo->addItem(QString::fromUtf8(u8"640\u00D7480"));
    m_resCombo->addItem(QString::fromUtf8(u8"1280\u00D7720"));
    h->addWidget(m_resCombo);

    m_fullBtn = new QPushButton(QString::fromUtf8(u8"\u5168\u5C4F"), w);
    h->addWidget(m_fullBtn);

    m_durLabel = new QLabel(QString::fromUtf8(u8"00:00"), w);
    m_durLabel->setObjectName(QString::fromUtf8(u8"Duration"));
    h->addWidget(m_durLabel);

    connect(m_callBtn, &QPushButton::clicked, this, [this]() { startCall(false); });
    connect(m_videoBtn, &QPushButton::clicked, this, [this]() { startCall(true); });
    connect(m_hangBtn, &QPushButton::clicked, this, &MainWindow::onHangupClicked);
    connect(m_muteBtn, &QPushButton::toggled, this, &MainWindow::onMuteToggled);
    connect(m_resCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onResolutionChanged);
    connect(m_fullBtn, &QPushButton::clicked, this, &MainWindow::onToggleFullscreen);
    connect(m_uri, &QLineEdit::returnPressed, this, [this]() { startCall(false); });

    return w;
}

/* ---------------- 启动 ---------------- */

void MainWindow::bootEngine()
{
    if (m_engine->isStarted())
        return;
    QString err;

    // 端口可能被其它 SIP 程序占用（例如 vidgui），自动向后找一个空闲端口
    int port = m_port->value();
    bool started = m_engine->start(port, &err);
    while (!started && port < 5099) {
        port += 2;
        started = m_engine->start(port, &err);
    }

    if (!started) {
        appendLog(QString::fromUtf8(u8"\u542F\u52A8\u5931\u8D25\uFF1A%1").arg(err));
        setRegPill(QString::fromUtf8(u8"\u672A\u542F\u52A8"), QString::fromUtf8(u8"err"));
        m_state->setText(QString::fromUtf8(u8"pjsua \u542F\u52A8\u5931\u8D25"));
        return;
    }

    m_port->setValue(port);
    m_localAddress->setText(m_engine->localSipAddress());
    updateCallControls();
    appendLog(QString::fromUtf8(u8"pjsua \u5DF2\u542F\u52A8\uFF0CUDP \u7AEF\u53E3 %1").arg(port));
    m_state->setText(QString::fromUtf8(u8"pjsua \u5DF2\u542F\u52A8"));

    if (m_engine->hasVideoCodec())
        appendLog(QString::fromUtf8(u8"\u68C0\u6D4B\u5230\u89C6\u9891\u7F16\u7801\u5668\uFF0C\u53EF\u8FDB\u884C\u89C6\u9891\u901A\u8BDD"));
    else
        appendLog(QString::fromUtf8(u8"\u63D0\u793A\uFF1A\u5F53\u524D pjsua \u672A\u7F16\u8BD1\u89C6\u9891\u7F16\u7801\u5668\uFF08H264/VP8\uFF09\uFF0C\u89C6\u9891\u4EC5\u672C\u5730\u9884\u89C8\u53EF\u7528"));

    err.clear();
    if (m_engine->startPreview(0, 0, 0, nullptr, &err)) {
        attachPreviewWithRetry(0);
        appendLog(tr("本地摄像头预览已启动"));
    } else {
        appendLog(QString::fromUtf8(u8"\u672C\u5730\u9884\u89C8\u4E0D\u53EF\u7528\uFF1A%1").arg(err));
    }
}

/* ---------------- 注册 / 呼叫 ---------------- */

void MainWindow::attachPreviewWithRetry(int retry)
{
    QSize frameSize;
    const quintptr hwnd = m_engine->previewHwnd(&frameSize);
    if (hwnd) {
        m_local->attach(hwnd, frameSize);
        return;
    }
    if (retry < 10) {
        QTimer::singleShot(400, this, [this, retry]() {
            attachPreviewWithRetry(retry + 1);
        });
    }
}

void MainWindow::onRegisterClicked()
{
    if (!m_calls.isEmpty())
        return;
    if (!m_engine->isStarted())
        bootEngine();

    setRegPill(QString::fromUtf8(u8"\u6CE8\u518C\u4E2D\u2026"), QString::fromUtf8(u8""));

    QString err;
    if (!m_engine->registerAccount(m_server->text(), m_user->text(),
                                   m_pass->text(), &err)) {
        if (m_engine->isStarted())
            m_localAddress->setText(m_engine->localSipAddress());
        appendLog(QString::fromUtf8(u8"\u6CE8\u518C\u5931\u8D25\uFF1A%1").arg(err));
        setRegPill(QString::fromUtf8(u8"\u6CE8\u518C\u5931\u8D25"), QString::fromUtf8(u8"err"));
        return;
    }

    m_localAddress->setText(m_engine->localSipAddress());
    appendLog(tr("已提交账号 %1").arg(m_user->text()));
}

void MainWindow::startCall(bool video)
{
    if (!m_engine->isStarted() || !m_calls.isEmpty())
        return;

    QString uri = m_uri->text().trimmed();
    if (uri.isEmpty()) {
        setStatus(tr("请先填写对方的 SIP 地址"));
        return;
    }
    if (!uri.startsWith(QStringLiteral("sip:"), Qt::CaseInsensitive))
        uri.prepend(QStringLiteral("sip:"));

    if (video && !m_engine->canSendVideo()) {
        setStatus(tr("摄像头或视频编码器不可用，可使用语音呼叫"));
        return;
    }

    int callId = PJSUA_INVALID_ID;
    QString err;
    if (!m_engine->makeCall(uri, video, &callId, &err)) {
        setStatus(tr("呼叫失败：%1").arg(err));
        return;
    }

    CallCtx call;
    call.peer = uri;
    call.start = QDateTime::currentDateTime();
    call.video = video;
    call.token = ++m_nextCallToken;
    m_calls.insert(callId, call);
    updateCallControls();
    setStatus(video ? tr("正在发起视频呼叫：%1").arg(uri)
                    : tr("正在发起语音呼叫：%1").arg(uri));
}

void MainWindow::onHangupClicked()
{
    auto call = m_calls.begin();
    if (call == m_calls.end() || call->ending)
        return;

    QString err;
    if (!m_engine->hangup(call.key(), &err)) {
        setStatus(tr("挂断失败：%1").arg(err));
        return;
    }
    call->ending = true;
    dismissIncoming();
    updateCallControls();
    setStatus(tr("正在挂断"));
}

void MainWindow::onMuteToggled(bool on)
{
    if (!m_calls.isEmpty())
        m_engine->syncAudio(m_calls.constBegin().key(), on);
    m_muteBtn->setText(on ? tr("取消静音") : tr("静音"));
}

void MainWindow::onResolutionChanged(int index)
{
    const QSize sizes[] = {QSize(), QSize(320, 240), QSize(640, 480), QSize(1280, 720)};
    if (!m_engine->isStarted() || !m_calls.isEmpty() ||
        index < 0 || index >= int(sizeof(sizes) / sizeof(sizes[0])))
        return;

    const QSize size = sizes[index];
    const int width = size.isValid() ? size.width() : 0;
    const int height = size.isValid() ? size.height() : 0;

    QString err;
    if (m_engine->hasVideoCodec() && !m_engine->applyStreamSize(width, height, &err))
        appendLog(err);

    m_local->detach();
    if (m_engine->startPreview(width, height, 15, nullptr, &err)) {
        attachPreviewWithRetry();
    } else {
        appendLog(err);
        if (size.isValid() && m_engine->startPreview(0, 0, 0, nullptr, &err))
            attachPreviewWithRetry();
        else
            setStatus(tr("本地预览不可用：%1").arg(err));
    }
}

/* ---------------- pjsua 事件 ---------------- */

void MainWindow::onRegistered(bool ok, const QString &status)
{
    const bool direct = m_engine->localSipAddress().startsWith(QStringLiteral("sip:"));
    setRegPill(ok ? (direct ? tr("直连就绪") : tr("已注册")) : tr("未注册"),
               ok ? QStringLiteral("on") : QStringLiteral("err"));
    appendLog(QString::fromUtf8(u8"\u6CE8\u518C\u72B6\u6001\uFF1A%1").arg(status));
}

void MainWindow::onIncoming(int callId, const QString &remote, bool offersVideo)
{
    if (!m_calls.isEmpty()) {
        m_engine->reject(callId);
        return;
    }
    if (!m_engine->ring(callId))
        return;

    CallCtx call;
    call.peer = remote;
    call.start = QDateTime::currentDateTime();
    call.incoming = true;
    call.token = ++m_nextCallToken;
    m_calls.insert(callId, call);
    updateCallControls();
    RingTone::start();

    m_incomingDlg = new IncomingCallDialog(remote, offersVideo, m_engine->canSendVideo(), this);
    connect(m_incomingDlg, &IncomingCallDialog::answerRequested, this, [this, callId](bool video) {
        auto call = m_calls.find(callId);
        if (call == m_calls.end() || call->ending)
            return;

        QString err;
        if (!m_engine->answer(callId, video, &err)) {
            m_incomingDlg->showAnswerError(tr("接听失败：%1").arg(err));
            return;
        }

        call->video = video;
        dismissIncoming();
        setStatus(tr("正在接通"));
    });
    connect(m_incomingDlg, &QDialog::rejected, this, [this, callId]() {
        auto call = m_calls.find(callId);
        if (call == m_calls.end() || call->ending)
            return;
        m_incomingDlg = nullptr;
        RingTone::stop();
        QString err;
        call->ending = m_engine->reject(callId, &err);
        updateCallControls();
        setStatus(call->ending ? tr("已拒接") : tr("拒接失败：%1").arg(err));
    });

    m_incomingDlg->show();
    m_incomingDlg->raise();
    m_incomingDlg->activateWindow();
    setStatus(offersVideo ? tr("视频来电：%1").arg(remote)
                          : tr("语音来电：%1").arg(remote));
}

void MainWindow::dismissIncoming()
{
    RingTone::stop();
    if (m_incomingDlg) {
        m_incomingDlg->accept();
        m_incomingDlg = nullptr;
    }
}

void MainWindow::onCallState(int callId, int state, int status)
{
    auto call = m_calls.find(callId);
    if (call == m_calls.end() || call->ending)
        return;

    if (state == PJSIP_INV_STATE_CONFIRMED && !call->answered) {
        call->answered = true;
        call->answeredAt = QDateTime::currentDateTime();
        updateCallControls();
        m_networkStatus->begin(call->video);
        m_timer->start();
        setStatus(call->video ? tr("已接通，正在等待远端视频") : tr("语音通话中"));
        onMediaActive(callId);
    } else if (state == PJSIP_INV_STATE_EARLY && !call->incoming && !call->answered) {
        setStatus(status == PJSIP_SC_RINGING ? tr("对方响铃中") : tr("呼叫进行中"));
    } else if (state == PJSIP_INV_STATE_CONNECTING && !call->answered) {
        setStatus(tr("正在接通"));
    }
}

void MainWindow::onMediaActive(int callId)
{
    auto call = m_calls.find(callId);
    if (call == m_calls.end() || call->ending)
        return;
    m_engine->syncAudio(callId, m_muteBtn->isChecked());
    if (call->answered && call->video)
        attachRemoteVideo(callId, call->token);
}

void MainWindow::attachRemoteVideo(int callId, quint64 token, int retry)
{
    const auto call = m_calls.constFind(callId);
    if (call == m_calls.constEnd() || call->token != token || call->ending)
        return;

    quintptr hwnd = 0;
    QSize frameSize;
    if (m_engine->remoteVideoHwnd(callId, &hwnd, nullptr, &frameSize) && hwnd) {
        m_remote->attach(hwnd, frameSize);
        m_state->setText(tr("视频通话中"));
        return;
    }

    if (retry < 3) {
        QTimer::singleShot(700, this, [this, callId, token, retry]() {
            attachRemoteVideo(callId, token, retry + 1);
        });
    } else {
        setStatus(tr("已接通，远端视频不可用"));
    }
}

void MainWindow::onCallEnded(int callId, const QString &remote, int lastStatus)
{
    Q_UNUSED(remote)
    const auto call = m_calls.constFind(callId);
    if (call == m_calls.constEnd())
        return;

    const bool connected = call->answered;
    const bool incoming = call->incoming;
    dismissIncoming();
    finalizeCall(callId, lastStatus);

    m_remote->detach();
    m_timer->stop();
    m_networkStatus->end();
    m_durLabel->setText(QStringLiteral("00:00"));
    updateCallControls();

    if (connected)
        setStatus(tr("通话结束"));
    else if (lastStatus == PJSIP_SC_BUSY_HERE)
        setStatus(incoming ? tr("已拒接") : tr("对方忙或已拒接"));
    else if (lastStatus == PJSIP_SC_REQUEST_TIMEOUT)
        setStatus(tr("呼叫超时，请检查对方的 SIP 地址和网络"));
    else if (lastStatus == PJSIP_SC_REQUEST_TERMINATED)
        setStatus(incoming ? tr("对方已取消呼叫") : tr("已取消呼叫"));
    else
        setStatus(tr("通话未接通（SIP %1）").arg(lastStatus));
}

void MainWindow::finalizeCall(int callId, int lastStatus)
{
    auto it = m_calls.find(callId);
    if (it == m_calls.end())
        return;

    const CallCtx c = it.value();
    m_calls.erase(it);

    const QDateTime now = QDateTime::currentDateTime();

    CallRecord r;
    r.time      = c.start;
    r.peer      = c.peer;
    r.direction = c.incoming ? QString::fromUtf8(u8"\u547C\u5165") : QString::fromUtf8(u8"\u547C\u51FA");

    if (c.answered) {
        r.result      = QString::fromUtf8(u8"\u5DF2\u63A5\u542C");
        r.durationSec = int(c.answeredAt.secsTo(now));
        if (r.durationSec < 0)
            r.durationSec = 0;
    } else if (c.incoming) {
        r.result = (lastStatus == 486) ? QString::fromUtf8(u8"\u62D2\u63A5")
                                       : QString::fromUtf8(u8"\u672A\u63A5");
        r.missed = (r.result == QString::fromUtf8(u8"\u672A\u63A5"));
    } else {
        r.result = QString::fromUtf8(u8"\u672A\u63A5\u901A");
    }

    CallHistory::instance().add(r);
    refreshHistoryTable();
}

/* ---------------- 界面辅助 ---------------- */

void MainWindow::onTick()
{
    for (auto it = m_calls.constBegin(); it != m_calls.constEnd(); ++it) {
        if (it->answered) {
            int secs = int(it->answeredAt.secsTo(QDateTime::currentDateTime()));
            if (secs < 0) secs = 0;
            m_durLabel->setText(QString::fromUtf8(u8"%1:%2")
                                    .arg(secs / 60, 2, 10, QLatin1Char('0'))
                                    .arg(secs % 60, 2, 10, QLatin1Char('0')));
            if (!it->ending) {
                m_networkStatus->updateStats(m_engine->mediaStats(it.key()));
                if (it->video && m_remote->childHwnd()) {
                    quintptr hwnd = 0;
                    QSize frameSize;
                    if (m_engine->remoteVideoHwnd(it.key(), &hwnd, nullptr, &frameSize))
                        m_remote->attach(hwnd, frameSize);
                }
            }
            break;
        }
    }
}

void MainWindow::refreshHistoryTable()
{
    const QList<CallRecord> &recs = CallHistory::instance().records();
    m_historyTable->setRowCount(recs.size());

    for (int i = 0; i < recs.size(); ++i) {
        const CallRecord &r = recs.at(i);

        auto *t = new QTableWidgetItem(r.time.toString(QString::fromUtf8(u8"MM-dd HH:mm")));
        t->setToolTip(r.time.toString(QString::fromUtf8(u8"yyyy-MM-dd HH:mm:ss")));
        m_historyTable->setItem(i, 0, t);

        auto *d = new QTableWidgetItem(r.direction + QLatin1Char('/') + r.result);
        m_historyTable->setItem(i, 1, d);

        auto *p = new QTableWidgetItem(r.peer);
        p->setToolTip(r.peer);
        m_historyTable->setItem(i, 2, p);

        auto *len = new QTableWidgetItem(QString::fromUtf8(u8"%1:%2")
                                             .arg(r.durationSec / 60, 2, 10, QLatin1Char('0'))
                                             .arg(r.durationSec % 60, 2, 10, QLatin1Char('0')));
        m_historyTable->setItem(i, 3, len);

        if (r.missed) {
            const QBrush red(QColor("#cf222e"));
            d->setForeground(red);
            p->setForeground(red);
        } else if (r.result == QString::fromUtf8(u8"\u5DF2\u63A5\u542C")) {
            d->setForeground(QBrush(QColor("#1a7f37")));
        }

        d->setToolTip(QString::fromUtf8(u8"\u7ED3\u679C\uFF1A%1  \u65F6\u957F\uFF1A%2 \u79D2").arg(r.result).arg(r.durationSec));
    }
}

void MainWindow::appendLog(const QString &line)
{
    if (!m_logView)
        return;
    m_logView->appendPlainText(line);
}

void MainWindow::setRegPill(const QString &text, const QString &kind)
{
    QString name = QString::fromUtf8(u8"Pill");
    if (kind == QString::fromUtf8(u8"on"))
        name = QString::fromUtf8(u8"PillOn");
    else if (kind == QString::fromUtf8(u8"err"))
        name = QString::fromUtf8(u8"PillErr");

    m_regPill->setObjectName(name);
    m_regPill->setText(text);
    m_regPill->style()->unpolish(m_regPill);
    m_regPill->style()->polish(m_regPill);
}

void MainWindow::updateCallControls()
{
    const bool busy = !m_calls.isEmpty();
    const bool ending = busy && m_calls.constBegin()->ending;
    const bool ready = m_engine->isStarted();
    m_callBtn->setEnabled(ready && !busy);
    m_videoBtn->setEnabled(ready && !busy);
    m_hangBtn->setEnabled(busy && !ending);
    m_regBtn->setEnabled(!busy);
    m_muteBtn->setEnabled(busy && !ending);
    m_networkBtn->setEnabled(busy && !ending && m_calls.constBegin()->answered);
    m_resCombo->setEnabled(ready && !busy);
    if (!busy)
        m_muteBtn->setChecked(false);
}

void MainWindow::setStatus(const QString &text)
{
    m_state->setText(text);
    appendLog(text);
}

/* ---------------- 联系人 / 记录 ---------------- */

void MainWindow::onAddContact()
{
    bool ok = false;
    QString text = QInputDialog::getText(
        this, QString::fromUtf8(u8"\u6DFB\u52A0\u8054\u7CFB\u4EBA"),
        QString::fromUtf8(u8"SIP \u5730\u5740\uFF1A"), QLineEdit::Normal,
        QString::fromUtf8(u8"sip:"), &ok);
    if (!ok)
        return;

    text = text.trimmed();
    if (text.isEmpty())
        return;
    if (!text.startsWith(QString::fromUtf8(u8"sip:"), Qt::CaseInsensitive))
        text.prepend(QString::fromUtf8(u8"sip:"));

    m_contacts->addItem(text);
}

void MainWindow::onRemoveContact()
{
    QListWidgetItem *item = m_contacts->currentItem();
    if (!item)
        return;
    delete m_contacts->takeItem(m_contacts->row(item));
}

void MainWindow::onContactActivated(QListWidgetItem *item)
{
    if (!item)
        return;
    m_uri->setText(item->text());
    startCall(false);
}

void MainWindow::onClearHistory()
{
    CallHistory::instance().clear();
    refreshHistoryTable();
    appendLog(QString::fromUtf8(u8"\u901A\u8BDD\u8BB0\u5F55\u5DF2\u6E05\u7A7A"));
}

/* ---------------- 窗口 ---------------- */

void MainWindow::onToggleFullscreen()
{
    if (!m_fullscreen) {
        m_headerBar->hide();
        m_sideBar->hide();
        m_callBar->hide();
        showFullScreen();
        m_fullBtn->setText(QString::fromUtf8(u8"\u9000\u51FA\u5168\u5C4F"));
        m_fullscreen = true;
    } else {
        m_headerBar->show();
        m_sideBar->show();
        m_callBar->show();
        showNormal();
        m_fullBtn->setText(QString::fromUtf8(u8"\u5168\u5C4F"));
        m_fullscreen = false;
    }
}

void MainWindow::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Qt::Key_Escape && m_fullscreen) {
        onToggleFullscreen();
        return;
    }
    QMainWindow::keyPressEvent(e);
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    dismissIncoming();
    m_timer->stop();
    m_networkStatus->end();
    m_local->detach();
    m_remote->detach();
    m_engine->stop();
    e->accept();
}
