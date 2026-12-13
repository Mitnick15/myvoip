#pragma once

#include <QWidget>

/**
 * 视频显示宿主：pjsua 的视频渲染窗口是原生 HWND，
 * 这里把它 SetParent 到本控件的窗口句柄下，并跟随控件大小移动。
 */
class VideoHost : public QWidget
{
    Q_OBJECT
public:
    explicit VideoHost(QWidget *parent = nullptr);

    void attach(quintptr childHwnd, const QSize &frameSize);
    void detach();
    quintptr childHwnd() const { return m_child; }

protected:
    void paintEvent(QPaintEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;

private:
    void layoutChild();

    quintptr m_child = 0;
    qintptr m_originalStyle = 0;
    QSize m_frameSize;
};
