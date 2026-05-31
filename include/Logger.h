#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <iostream>
#include <ctime>
#include <iomanip>
#include <sstream>

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class Logger {
private:
    static Logger* instance;
    std::ofstream logFile;
    bool consoleOutput;
    bool fileOutput;
    LogLevel minLevel;
    
    Logger();
    ~Logger();
    std::string getCurrentTime();
    std::string levelToString(LogLevel level);
    void writeLog(LogLevel level, const std::string& message);
    
public:
    static Logger* getInstance();
    static void destroyInstance();
    
    void setConsoleOutput(bool enable) { consoleOutput = enable; }
    void setFileOutput(bool enable) { fileOutput = enable; }
    void setMinLevel(LogLevel level) { minLevel = level; }
    
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
};

// Convenience macros
#define LOG_DEBUG(msg) Logger::getInstance()->debug(msg)
#define LOG_INFO(msg) Logger::getInstance()->info(msg)
#define LOG_WARNING(msg) Logger::getInstance()->warning(msg)
#define LOG_ERROR(msg) Logger::getInstance()->error(msg)

#endif // LOGGER_H

