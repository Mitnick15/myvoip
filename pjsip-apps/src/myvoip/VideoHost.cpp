#include "VideoHost.h"

#include <QPainter>
#include <QResizeEvent>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

VideoHost::VideoHost(QWidget *parent)
    : QWidget(parent)
{
    // 必须有原生窗口句柄，才能 SetParent 外部的 HWND
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_NoSystemBackground);
    setAutoFillBackground(false);
    setMinimumSize(160, 120);
}

void VideoHost::attach(quintptr childHwnd)
{
    if (!childHwnd)
        return;

    HWND child = reinterpret_cast<HWND>(childHwnd);
    HWND host = reinterpret_cast<HWND>(winId());

    m_child = childHwnd;
    SetParent(child, host);
    SetWindowLongPtr(child, GWL_STYLE,
                     GetWindowLongPtr(child, GWL_STYLE) | WS_CHILD | WS_VISIBLE);
    ShowWindow(child, SW_SHOW);
    layoutChild();
    raise();
}

void VideoHost::detach()
{
    if (!m_child)
        return;

    HWND child = reinterpret_cast<HWND>(m_child);
    ShowWindow(child, SW_HIDE);
    SetParent(child, nullptr);
    m_child = 0;
}

void VideoHost::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#eaeef2"));
}

void VideoHost::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    layoutChild();
}

void VideoHost::layoutChild()
{
    if (!m_child)
        return;

    HWND child = reinterpret_cast<HWND>(m_child);
    MoveWindow(child, 0, 0, width(), height(), TRUE);
}
