#pragma once

#include <QDialog>

class QLabel;

class IncomingCallDialog : public QDialog
{
    Q_OBJECT
public:
    IncomingCallDialog(const QString &caller, bool offersVideo, bool canSendVideo,
                       QWidget *parent = nullptr);

    void showAnswerError(const QString &error);

signals:
    void answerRequested(bool video);

private:
    QLabel *m_hint = nullptr;
};
