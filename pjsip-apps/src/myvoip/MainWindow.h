#pragma once

#include <QDateTime>
#include <QHash>
#include <QMainWindow>
#include <QPointer>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTimer;

class IncomingCallDialog;
class NetworkStatusDialog;
class VoiPEngine;
class VideoHost;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;

private slots:
    void bootEngine();
    void onRegisterClicked();
    void startCall(bool video);
    void onHangupClicked();
    void onMuteToggled(bool on);
    void onResolutionChanged(int index);
    void onToggleFullscreen();

    void onRegistered(bool ok, const QString &status);
    void onIncoming(int callId, const QString &remote, bool offersVideo);
    void onCallState(int callId, int state, int status);
    void onMediaActive(int callId);
    void onCallEnded(int callId, const QString &remote, int lastStatus);
    void onTick();

    void onAddContact();
    void onRemoveContact();
    void onContactActivated(QListWidgetItem *item);
    void onClearHistory();

private:
    QWidget *buildHeader();
    QWidget *buildSidebar();
    QWidget *buildVideoArea();
    QWidget *buildCallBar();
    void refreshHistoryTable();
    void appendLog(const QString &line);
    void setRegPill(const QString &text, const QString &kind);
    void finalizeCall(int callId, int lastStatus);
    void attachRemoteVideo(int callId, quint64 token, int retry = 0);
    void attachPreviewWithRetry(int retry = 0);
    void dismissIncoming();
    void updateCallControls();
    void setStatus(const QString &text);

    struct CallCtx {
        QString   peer;
        QDateTime start;
        QDateTime answeredAt;
        bool      incoming = false;
        bool      answered = false;
        bool      video = false;
        bool      ending = false;
        quint64   token = 0;
    };

    VoiPEngine *m_engine = nullptr;
    NetworkStatusDialog *m_networkStatus = nullptr;

    QLineEdit   *m_server  = nullptr;
    QLineEdit   *m_user    = nullptr;
    QLineEdit   *m_pass    = nullptr;
    QSpinBox    *m_port    = nullptr;
    QPushButton *m_regBtn  = nullptr;
    QLabel      *m_regPill = nullptr;

    QListWidget  *m_contacts     = nullptr;
    QTableWidget *m_historyTable = nullptr;

    VideoHost *m_remote = nullptr;
    VideoHost *m_local  = nullptr;

    QWidget *m_headerBar = nullptr;
    QWidget *m_sideBar   = nullptr;
    QWidget *m_callBar   = nullptr;
    QPlainTextEdit *m_logView = nullptr;

    QLineEdit   *m_uri      = nullptr;
    QPushButton *m_callBtn  = nullptr;
    QPushButton *m_videoBtn = nullptr;
    QPushButton *m_hangBtn  = nullptr;
    QPushButton *m_muteBtn  = nullptr;
    QPushButton *m_fullBtn  = nullptr;
    QPushButton *m_networkBtn = nullptr;
    QComboBox   *m_resCombo = nullptr;
    QLabel      *m_durLabel = nullptr;
    QLabel      *m_state    = nullptr;
    QLabel      *m_localAddress = nullptr;

    QTimer *m_timer = nullptr;

    QHash<int, CallCtx> m_calls;
    QPointer<IncomingCallDialog> m_incomingDlg;
    quint64 m_nextCallToken = 0;
    bool m_fullscreen = false;
};
