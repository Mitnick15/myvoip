#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

struct CallRecord
{
    QDateTime time;          // 呼叫开始时间
    QString   direction;     // "\u547C\u51FA" / "\u547C\u5165"
    QString   peer;          // 对端 SIP URI
    int       durationSec = 0;
    QString   result;        // "\u5DF2\u63A5\u542C" / "\u672A\u63A5" / "\u62D2\u63A5" / "\u672A\u63A5\u901A" / "\u547C\u53EB\u5931\u8D25"
    bool      missed = false; // 用于界面标红
};

/**
 * 通话记录：保存在 exe 同目录 callhistory.json，最多 300 条。
 */
class CallHistory
{
public:
    static CallHistory &instance();

    void load();
    void save();
    void add(const CallRecord &rec);
    void clear();

    const QList<CallRecord> &records() const { return m_records; }

private:
    CallHistory() = default;
    QString filePath() const;

    QList<CallRecord> m_records;
};
