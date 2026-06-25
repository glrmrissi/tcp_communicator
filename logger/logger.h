#ifndef LOGGER_H
#define LOGGER_H

#include <string>

enum class LogLevel {
    INFO,
    WARNING,
    ERR,
    DEBUG
};

class Logger {
public:
    static Logger& getInstance();

    void log(LogLevel level, const std::string& message);

private:
    Logger() = default;
    
    std::string levelToString(LogLevel level);
};

#endif