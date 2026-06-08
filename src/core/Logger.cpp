#include "core/Logger.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfoList>
#include <QRegularExpression>
#include <QTextStream>

namespace DivineMap {

namespace {
QString g_logPath;
}

void Logger::initialize(const QString& logDirectory, int retentionCount)
{
    QDir().mkpath(logDirectory);
    rotateLogs(logDirectory, retentionCount);
    g_logPath = logDirectory + QStringLiteral("/DivineMap-")
        + QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-hhmmss"))
        + QStringLiteral(".log");
    info(QStringLiteral("DivineMap log initialized"));
}

void Logger::info(const QString& message)
{
    writeLine(QStringLiteral("INFO"), message);
}

void Logger::warning(const QString& message)
{
    writeLine(QStringLiteral("WARN"), message);
}

void Logger::error(const QString& message)
{
    writeLine(QStringLiteral("ERROR"), message);
}

QString Logger::redact(const QString& message)
{
    QString result = message;
    const QList<QRegularExpression> patterns = {
        QRegularExpression(QStringLiteral("(key=)[^&\\s]+"), QRegularExpression::CaseInsensitiveOption),
        QRegularExpression(QStringLiteral("(JsApiKey\\s*[:=]\\s*)\\S+"), QRegularExpression::CaseInsensitiveOption),
        QRegularExpression(QStringLiteral("(JsSecurityCode\\s*[:=]\\s*)\\S+"), QRegularExpression::CaseInsensitiveOption),
        QRegularExpression(QStringLiteral("(WebServiceKey\\s*[:=]\\s*)\\S+"), QRegularExpression::CaseInsensitiveOption),
        QRegularExpression(QStringLiteral("([A-Za-z0-9_\\-]{24,})"))
    };
    for (const QRegularExpression& pattern : patterns) {
        result.replace(pattern, QStringLiteral("\\1[REDACTED]"));
    }
    if (result.size() > 2000) {
        result = result.left(2000) + QStringLiteral("...[truncated]");
    }
    return result;
}

QString Logger::currentLogPath()
{
    return g_logPath;
}

void Logger::writeLine(const QString& level, const QString& message)
{
    if (g_logPath.isEmpty()) {
        return;
    }
    QFile file(g_logPath);
    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        return;
    }
    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    stream << QDateTime::currentDateTimeUtc().toString(Qt::ISODate) << ' '
           << level << ' ' << redact(message) << '\n';
}

void Logger::rotateLogs(const QString& logDirectory, int retentionCount)
{
    QDir dir(logDirectory);
    const QFileInfoList files = dir.entryInfoList(
        {QStringLiteral("DivineMap-*.log")},
        QDir::Files,
        QDir::Time);
    for (int i = retentionCount - 1; i < files.size(); ++i) {
        QFile::remove(files.at(i).absoluteFilePath());
    }
}

} // namespace DivineMap
