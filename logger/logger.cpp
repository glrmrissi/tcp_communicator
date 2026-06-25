#include "logger.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

const char* RESET   = "\033[0m";
const char* RED     = "\033[31m";
const char* YELLOW  = "\033[33m";
const char* GREEN   = "\033[32m";
const char* PURPLE     = "\033[35m";


Logger& Logger::getInstance() {
    static Logger instance;
    
    #ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
    #endif

    return instance;
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::INFO:    
            return std::string(GREEN) + "[INFO] " + RESET;
        case LogLevel::WARNING: 
            return std::string(YELLOW) + "[WARN] " + RESET;
        case LogLevel::ERR:     
            return std::string(RED) + "[ERROR]" + RESET;
        case LogLevel::DEBUG:     
            return std::string(PURPLE) + "[DEBUG]" + RESET;
        default:                
            return "[LOG]";
    }
}

void Logger::log(LogLevel level, const std::string& message) {
    std::cout << levelToString(level) << " " << message << std::endl;
}