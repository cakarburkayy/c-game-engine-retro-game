#include "Logger.h"
#include "Config.h"
#include <iostream>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(dir) _mkdir(dir.c_str())
#else
#include <sys/stat.h>
#define MKDIR(dir) mkdir(dir.c_str(), 0755)
#endif

Logger* Logger::instance = nullptr;

Logger::Logger() : consoleOutput(true), fileOutput(true), minLevel(LogLevel::INFO) {
    // Create logs directory if it doesn't exist
    std::string logDir = Config::Paths::LOG_DIR;
    if (logDir.back() == '/') {
        logDir.pop_back();
    }
    
    try {
        MKDIR(logDir);
    } catch (...) {
        // Directory might already exist
    }
    
    // Open log file
    logFile.open(Config::Paths::LOG_FILE, std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "Warning: Could not open log file: " << Config::Paths::LOG_FILE << std::endl;
        fileOutput = false;
    }
    
    // Set minimum log level based on DEBUG_MODE
    #ifdef DEBUG_MODE
    if (DEBUG_MODE) {
        minLevel = LogLevel::DEBUG;
    }
    #endif
}

Logger::~Logger() {
    if (logFile.is_open()) {
        logFile.close();
    }
}

Logger* Logger::getInstance() {
    if (!instance) {
        instance = new Logger();
    }
    return instance;
}

void Logger::destroyInstance() {
    if (instance) {
        delete instance;
        instance = nullptr;
    }
}

std::string Logger::getCurrentTime() {
    auto now = std::time(nullptr);
    auto tm = *std::localtime(&now);
    
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void Logger::writeLog(LogLevel level, const std::string& message) {
    if (level < minLevel) {
        return;
    }
    
    std::string timestamp = getCurrentTime();
    std::string levelStr = levelToString(level);
    std::string logMessage = "[" + timestamp + "] [" + levelStr + "] " + message;
    
    if (consoleOutput) {
        if (level == LogLevel::ERROR) {
            std::cerr << logMessage << std::endl;
        } else {
            std::cout << logMessage << std::endl;
        }
    }
    
    if (fileOutput && logFile.is_open()) {
        logFile << logMessage << std::endl;
        logFile.flush();
    }
}

void Logger::debug(const std::string& message) {
    writeLog(LogLevel::DEBUG, message);
}

void Logger::info(const std::string& message) {
    writeLog(LogLevel::INFO, message);
}

void Logger::warning(const std::string& message) {
    writeLog(LogLevel::WARNING, message);
}

void Logger::error(const std::string& message) {
    writeLog(LogLevel::ERROR, message);
}

