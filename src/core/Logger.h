#pragma once

#include <QString>

namespace DivineMap {

class Logger
{
public:
    static void initialize(const QString& logDirectory, int retentionCount = 10);
    static void info(const QString& message);
    static void warning(const QString& message);
    static void error(const QString& message);
    static QString redact(const QString& message);
    static QString currentLogPath();

private:
    static void writeLine(const QString& level, const QString& message);
    static void rotateLogs(const QString& logDirectory, int retentionCount);
};

} // namespace DivineMap
