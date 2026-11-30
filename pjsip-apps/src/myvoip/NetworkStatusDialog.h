#pragma once

#include "VoiPEngine.h"

#include <QDialog>
#include <QElapsedTimer>
#include <QList>

class QTableWidget;

class NetworkStatusDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NetworkStatusDialog(QWidget *parent = nullptr);

    void begin(bool videoRequested);
    void updateStats(const QVector<VoiPEngine::MediaStats> &streams);
    void end();

private:
    struct Sample {
        qint64 timeMs;
        VoiPEngine::MediaStats stats;
    };

    void updateRow(int row, const VoiPEngine::MediaStats *stats, qint64 timeMs);
    void showVideoRow(bool visible);

    QTableWidget *m_table = nullptr;
    QElapsedTimer m_clock;
    QList<Sample> m_samples[2];
    bool m_videoRequested = false;
};
