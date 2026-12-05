#include "NetworkStatusDialog.h"

#include <QColor>
#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
constexpr qint64 sampleWindowMs = 3000;
const auto unavailable = QStringLiteral("—");

QString numberOrDash(double value)
{
    return value < 0 ? unavailable : QString::number(value, 'f', 1);
}
}

NetworkStatusDialog::NetworkStatusDialog(QWidget *parent)
    : QDialog(parent, Qt::Tool)
{
    setWindowTitle(tr("通话网络状况"));
    setAttribute(Qt::WA_ShowWithoutActivating);
    setMinimumWidth(590);

    auto *layout = new QVBoxLayout(this);
    m_table = new QTableWidget(2, 7, this);
    m_table->setHorizontalHeaderLabels({tr("媒体"), tr("发送 kb/s"), tr("接收 kb/s"),
                                       tr("接收丢包"), tr("抖动 ms"), tr("RTT ms"), tr("状况")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->hide();
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->setFocusPolicy(Qt::NoFocus);
    for (int row = 0; row < m_table->rowCount(); ++row) {
        m_table->setRowHeight(row, 27);
        for (int column = 0; column < m_table->columnCount(); ++column) {
            auto *item = new QTableWidgetItem;
            item->setTextAlignment(Qt::AlignCenter);
            m_table->setItem(row, column, item);
        }
    }
    m_table->item(0, 0)->setText(tr("语音"));
    m_table->item(1, 0)->setText(tr("视频"));
    m_table->horizontalHeaderItem(3)->setToolTip(tr("近 3 秒的本端接收丢包比例"));
    m_table->horizontalHeaderItem(4)->setToolTip(tr("接收媒体包的到达间隔波动"));
    m_table->horizontalHeaderItem(5)->setToolTip(tr("RTCP 测得的往返时延，需对端报告"));
    m_table->horizontalHeaderItem(6)->setToolTip(
        tr("质量为参考。丢包 ≥ 5%、抖动 ≥ 60 ms 或 RTT ≥ 400 ms 时标为较差；"
           "丢包 ≥ 2%、抖动 ≥ 35 ms 或 RTT ≥ 250 ms 时标为有波动。"));
    layout->addWidget(m_table);

    auto *note = new QLabel(tr("每秒刷新。无新收包也可能是静音或媒体未发送。"), this);
    note->setWordWrap(true);
    layout->addWidget(note);
    showVideoRow(false);
}

void NetworkStatusDialog::begin(bool videoRequested)
{
    m_videoRequested = videoRequested;
    for (auto &samples : m_samples)
        samples.clear();
    m_clock.start();
    updateStats({});
    show();
}

void NetworkStatusDialog::updateStats(const QVector<VoiPEngine::MediaStats> &streams)
{
    if (!m_clock.isValid())
        return;

    const VoiPEngine::MediaStats *byType[2] = {};
    for (const auto &stats : streams)
        byType[stats.video ? 1 : 0] = &stats;

    const qint64 timeMs = m_clock.elapsed();
    showVideoRow(m_videoRequested || byType[1]);
    for (int row = 0; row < 2; ++row)
        updateRow(row, byType[row], timeMs);
}

void NetworkStatusDialog::end()
{
    m_clock.invalidate();
    hide();
}

void NetworkStatusDialog::updateRow(int row, const VoiPEngine::MediaStats *stats, qint64 timeMs)
{
    auto &samples = m_samples[row];
    double sendRate = -1, receiveRate = -1, loss = -1, jitter = -1, rtt = -1;
    QString quality = timeMs < sampleWindowMs ? tr("等待媒体") : tr("媒体未建立");
    QColor color(QStringLiteral("#57606a"));

    if (!stats) {
        samples.clear();
    } else {
        if (!samples.isEmpty()) {
            const auto &last = samples.last().stats;
            if (last.startedMs != stats->startedMs || last.sentBytes > stats->sentBytes ||
                last.receivedBytes > stats->receivedBytes ||
                last.receivedPackets > stats->receivedPackets)
                samples.clear();
        }
        samples.append(Sample{timeMs, *stats});
        while (samples.size() > 1 && timeMs - samples.at(1).timeMs >= sampleWindowMs)
            samples.removeFirst();

        quality = tr("采集中");
        const auto &first = samples.first();
        const qint64 elapsed = timeMs - first.timeMs;
        if (elapsed > 0) {
            if (stats->sending)
                sendRate = 8.0 * (stats->sentBytes - first.stats.sentBytes) / elapsed;
            if (stats->receiving)
                receiveRate = 8.0 * (stats->receivedBytes - first.stats.receivedBytes) / elapsed;
        }

        const auto received = stats->receivedPackets - first.stats.receivedPackets;
        const auto lost = stats->lostPackets > first.stats.lostPackets
            ? stats->lostPackets - first.stats.lostPackets : 0;
        if (received > 0 || lost > 0)
            loss = 100.0 * lost / (double(received) + lost);
        if (received > 0 && stats->jitterUs >= 0)
            jitter = stats->jitterUs / 1000.0;
        if (stats->rttUs >= 0)
            rtt = stats->rttUs / 1000.0;

        if (!stats->receiving) {
            quality = tr("仅发送");
        } else if (elapsed >= sampleWindowMs && received == 0) {
            quality = tr("无新收包");
        } else if (elapsed >= sampleWindowMs) {
            if (loss >= 5 || jitter >= 60 || rtt >= 400) {
                quality = tr("较差");
                color = QColor(QStringLiteral("#a40e26"));
            } else if (loss >= 2 || jitter >= 35 || rtt >= 250) {
                quality = tr("有波动");
                color = QColor(QStringLiteral("#895100"));
            } else {
                quality = tr("良好");
                color = QColor(QStringLiteral("#116329"));
            }
        }
    }

    m_table->item(row, 1)->setText(numberOrDash(sendRate));
    m_table->item(row, 2)->setText(numberOrDash(receiveRate));
    m_table->item(row, 3)->setText(loss < 0 ? unavailable : numberOrDash(loss) + QLatin1Char('%'));
    m_table->item(row, 4)->setText(numberOrDash(jitter));
    m_table->item(row, 5)->setText(numberOrDash(rtt));
    m_table->item(row, 6)->setText(quality);
    m_table->item(row, 6)->setForeground(color);
}

void NetworkStatusDialog::showVideoRow(bool visible)
{
    m_table->setRowHidden(1, !visible);
    m_table->setFixedHeight(m_table->horizontalHeader()->sizeHint().height() +
                            m_table->rowHeight(0) + (visible ? 27 : 0) +
                            2 * m_table->frameWidth());
}
