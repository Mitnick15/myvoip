#include "IncomingCallDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

IncomingCallDialog::IncomingCallDialog(const QString &caller, bool offersVideo,
                                       bool canSendVideo, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QString::fromUtf8(u8"\u6765\u7535"));
    setWindowFlag(Qt::WindowStaysOnTopHint, true);
    setModal(false);
    setAttribute(Qt::WA_DeleteOnClose);
    setFixedWidth(380);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(14);

    auto *title = new QLabel(offersVideo ? tr("视频来电") : tr("语音来电"), this);
    title->setStyleSheet(QString::fromUtf8(u8"font-size:16px; font-weight:600; color:#1f2328;"));
    root->addWidget(title);

    auto *name = new QLabel(caller, this);
    name->setTextFormat(Qt::PlainText);
    name->setStyleSheet(QString::fromUtf8(u8"font-size:20px; font-weight:600; color:#0969da;"));
    name->setWordWrap(true);
    root->addWidget(name);

    m_hint = new QLabel(this);
    m_hint->setTextFormat(Qt::PlainText);
    m_hint->setWordWrap(true);
    m_hint->setStyleSheet(QStringLiteral("color:#656d76;"));
    m_hint->hide();
    root->addWidget(m_hint);
    if (offersVideo && !canSendVideo)
        showAnswerError(tr("摄像头或视频编码器不可用，可语音接听。"));

    auto *row = new QHBoxLayout;
    row->setSpacing(12);

    auto *rejectBtn = new QPushButton(QString::fromUtf8(u8"\u62D2\u63A5"), this);
    rejectBtn->setObjectName(QString::fromUtf8(u8"Danger"));
    rejectBtn->setMinimumHeight(36);
    auto *answerBtn = new QPushButton(tr("语音接听"), this);
    answerBtn->setObjectName(QString::fromUtf8(u8"Primary"));
    answerBtn->setMinimumHeight(36);

    row->addWidget(rejectBtn);
    row->addWidget(answerBtn);
    if (offersVideo) {
        auto *videoBtn = new QPushButton(tr("视频接听"), this);
        videoBtn->setMinimumHeight(36);
        videoBtn->setEnabled(canSendVideo);
        row->addWidget(videoBtn);
        connect(videoBtn, &QPushButton::clicked, this, [this]() { emit answerRequested(true); });
    }
    root->addLayout(row);

    connect(answerBtn, &QPushButton::clicked, this, [this]() { emit answerRequested(false); });
    connect(rejectBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void IncomingCallDialog::showAnswerError(const QString &error)
{
    m_hint->setText(error);
    m_hint->show();
}
