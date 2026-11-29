#include "CallHistory.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

CallHistory &CallHistory::instance()
{
    static CallHistory inst;
    return inst;
}

QString CallHistory::filePath() const
{
    return QCoreApplication::applicationDirPath() + "/callhistory.json";
}

void CallHistory::load()
{
    m_records.clear();

    QFile f(filePath());
    if (!f.open(QIODevice::ReadOnly))
        return;

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    f.close();
    if (err.error != QJsonParseError::NoError || !doc.isArray())
        return;

    const QJsonArray arr = doc.array();
    for (const QJsonValue &v : arr) {
        QJsonObject o = v.toObject();
        CallRecord r;
        r.time        = QDateTime::fromString(o.value("time").toString(), Qt::ISODate);
        r.direction   = o.value("direction").toString();
        r.peer        = o.value("peer").toString();
        r.durationSec = o.value("duration").toInt();
        r.result      = o.value("result").toString();
        r.missed      = o.value("missed").toBool();
        m_records.append(r);
    }
}

void CallHistory::save()
{
    QJsonArray arr;
    for (const CallRecord &r : m_records) {
        QJsonObject o;
        o.insert("time",      r.time.toString(Qt::ISODate));
        o.insert("direction", r.direction);
        o.insert("peer",      r.peer);
        o.insert("duration",  r.durationSec);
        o.insert("result",    r.result);
        o.insert("missed",    r.missed);
        arr.append(o);
    }

    QFile f(filePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    f.close();
}

void CallHistory::add(const CallRecord &rec)
{
    m_records.prepend(rec);
    while (m_records.size() > 300)
        m_records.removeLast();
    save();
}

void CallHistory::clear()
{
    m_records.clear();
    save();
}
