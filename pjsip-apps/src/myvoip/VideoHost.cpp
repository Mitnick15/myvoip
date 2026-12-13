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

void VideoHost::attach(quintptr childHwnd, const QSize &frameSize)
{
    HWND child = reinterpret_cast<HWND>(childHwnd);
    if (!IsWindow(child))
        return;

    if (m_child != childHwnd) {
        detach();
        HWND host = reinterpret_cast<HWND>(winId());
        m_child = childHwnd;
        m_originalStyle = GetWindowLongPtr(child, GWL_STYLE);
        SetWindowLongPtr(child, GWL_STYLE,
                         (m_originalStyle & ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME)) | WS_CHILD);
        SetParent(child, host);
        SetWindowPos(child, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        ShowWindow(child, SW_SHOWNA);
        update();
    }

    if (!frameSize.isEmpty())
        m_frameSize = frameSize;
    layoutChild();
}

void VideoHost::detach()
{
    if (!m_child)
        return;

    HWND child = reinterpret_cast<HWND>(m_child);
    if (GetParent(child) == reinterpret_cast<HWND>(winId())) {
        ShowWindow(child, SW_HIDE);
        SetParent(child, nullptr);
        SetWindowLongPtr(child, GWL_STYLE, m_originalStyle & ~WS_VISIBLE);
    }
    m_child = 0;
    m_frameSize = QSize();
    update();
}

void VideoHost::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), m_child ? QColor("#171c23") : QColor("#eaeef2"));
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
    HWND host = reinterpret_cast<HWND>(winId());
    RECT bounds;
    RECT current;
    if (GetParent(child) != host || !GetClientRect(host, &bounds) || !GetWindowRect(child, &current))
        return;

    const QSize available(bounds.right - bounds.left, bounds.bottom - bounds.top);
    if (available.isEmpty())
        return;
    const QSize aspect = m_frameSize.isEmpty() ? QSize(4, 3) : m_frameSize;
    const QSize fitted = aspect.scaled(available, Qt::KeepAspectRatio);
    const int left = (available.width() - fitted.width()) / 2;
    const int top = (available.height() - fitted.height()) / 2;
    MapWindowPoints(nullptr, host, reinterpret_cast<POINT *>(&current), 2);
    if (current.left != left || current.top != top ||
        current.right - current.left != fitted.width() || current.bottom - current.top != fitted.height())
        MoveWindow(child, left, top, fitted.width(), fitted.height(), TRUE);
}
