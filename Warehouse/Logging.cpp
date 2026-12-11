#include "Logging.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iostream>
#include <stdexcept>

namespace {
    std::string toLowerString(std::string str) {
        std::transform(str.begin(), str.end(), str.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return str;
    }
}

std::string logLevelToString(LogLevel level) {
    switch (level) {
    case LogLevel::INFO:    return "INFO";
    case LogLevel::WARNING: return "WARNING";
    case LogLevel::ERROR:   return "ERROR";
    case LogLevel::ALERT:   return "ALERT";
    }
    return "INFO";
}

LogEvent::LogEvent(LogLevel lvl, std::string src, std::string msg, std::string ts)
    : timestamp(std::move(ts)),
    level(lvl),
    source(std::move(src)),
    message(std::move(msg)) {
}

std::string LogEvent::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &nowTime);
#else
    localtime_r(&nowTime, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

// --- TextFormatter ---

std::string TextFormatter::format(const LogEvent& event) const {
    std::ostringstream oss;
    oss << "[" << event.timestamp << "] ["
        << logLevelToString(event.level) << "] ["
        << event.source << "] "
        << event.message;
    return oss.str();
}

// --- JsonFormatter ---

std::string JsonFormatter::escapeJson(const std::string& str) {
    std::ostringstream oss;
    for (char ch : str) {
        switch (ch) {
        case '"':  oss << "\\\""; break;
        case '\\': oss << "\\\\"; break;
        case '\n': oss << "\\n";  break;
        case '\r': oss << "\\r";  break;
        case '\t': oss << "\\t";  break;
        default:   oss << ch;     break;
        }
    }
    return oss.str();
}

std::string JsonFormatter::toIsoTimestamp(const std::string& ts) {
    std::string iso = ts;
    auto spacePos = iso.find(' ');
    if (spacePos != std::string::npos) {
        iso[spacePos] = 'T';
    }
    return iso;
}

std::string JsonFormatter::format(const LogEvent& event) const {
    std::ostringstream oss;
    oss << "{"
        << "\"timestamp\": \"" << escapeJson(toIsoTimestamp(event.timestamp)) << "\", "
        << "\"level\": \"" << logLevelToString(event.level) << "\", "
        << "\"source\": \"" << escapeJson(event.source) << "\", "
        << "\"message\": \"" << escapeJson(event.message) << "\""
        << "}";
    return oss.str();
}

// --- CsvFormatter ---

std::string CsvFormatter::sanitizeCsvField(const std::string& str) {
    std::string clean = str;
    for (char& ch : clean) {
        if (ch == ';' || ch == '\n' || ch == '\r') {
            ch = ' ';
        }
    }
    return clean;
}

std::string CsvFormatter::format(const LogEvent& event) const {
    std::ostringstream oss;
    oss << sanitizeCsvField(event.timestamp) << ";"
        << logLevelToString(event.level) << ";"
        << sanitizeCsvField(event.source) << ";"
        << sanitizeCsvField(event.message);
    return oss.str();
}

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type) {
    std::string key = toLowerString(type);
    if (key == "text") return std::make_unique<TextFormatter>();
    if (key == "json") return std::make_unique<JsonFormatter>();
    if (key == "csv")  return std::make_unique<CsvFormatter>();
    throw std::invalid_argument("Unknown log format '" + type + "'. Allowed: text, json, csv");
}

// --- ConsoleLogger ---

ConsoleLogger::ConsoleLogger()
    : formatter_(std::make_unique<TextFormatter>()) {
}

void ConsoleLogger::log(const LogEvent& event) {
    std::string line = formatter_ ? formatter_->format(event) : event.message;
    writeFormatted(line);
}

void ConsoleLogger::writeFormatted(const std::string& formattedLine) {
    std::cout << formattedLine << std::endl;
}

void ConsoleLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("Formatter cannot be null");
    }
    formatter_ = std::move(formatter);
}

// --- FileLogger (RAII) ---

FileLogger::FileLogger(const std::string& filename)
    : filename_(filename),
    formatter_(std::make_unique<TextFormatter>()) {
    if (filename_.empty()) {
        throw std::invalid_argument("Log filename cannot be empty");
    }
    file_.open(filename_, std::ios::out | std::ios::app);
    if (!file_.is_open()) {
        throw std::runtime_error("FileLogger: failed to open file '" + filename_ + "'");
    }
}

FileLogger::~FileLogger() {
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
}

void FileLogger::log(const LogEvent& event) {
    std::string line = formatter_ ? formatter_->format(event) : event.message;
    writeFormatted(line);
}

void FileLogger::writeFormatted(const std::string& formattedLine) {
    if (!file_.is_open()) {
        throw std::runtime_error("FileLogger: file '" + filename_ + "' is not open");
    }
    file_ << formattedLine << std::endl;
    if (!file_.good()) {
        throw std::runtime_error("FileLogger: write error occurred for file '" + filename_ + "'");
    }
}

void FileLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("Formatter cannot be null");
    }
    formatter_ = std::move(formatter);
}

// --- NullLogger ---

void NullLogger::log(const LogEvent& /*event*/) {}

void NullLogger::writeFormatted(const std::string& /*formattedLine*/) {}

void NullLogger::setFormatter(std::unique_ptr<ILogFormatter> /*formatter*/) {}

// --- LoggingProxy ---

LoggingProxy::LoggingProxy()
    : currentLogger_(std::make_unique<ConsoleLogger>()),
    formatter_(std::make_unique<TextFormatter>()) {
}

void LoggingProxy::log(const LogEvent& event) {
    if (!currentLogger_ || currentLogger_->isNull()) {
        return;
    }
    std::string formatted = formatter_ ? formatter_->format(event) : event.message;
    currentLogger_->writeFormatted(formatted);
}

void LoggingProxy::writeFormatted(const std::string& formattedLine) {
    if (!currentLogger_ || currentLogger_->isNull()) {
        return;
    }
    currentLogger_->writeFormatted(formattedLine);
}

void LoggingProxy::setLogger(std::unique_ptr<ILogger> logger) {
    if (!logger) {
        throw std::invalid_argument("Target logger cannot be null");
    }
    currentLogger_ = std::move(logger);
}

void LoggingProxy::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("Formatter cannot be null");
    }
    formatter_ = std::move(formatter);
    currentLogger_->setFormatter(createFormatter(currentFormatName_));
}

void LoggingProxy::setLoggerFromString(const std::string& type, const std::string& filename) {
    std::string key = toLowerString(type);
    if (key == "console") {
        setLogger(std::make_unique<ConsoleLogger>());
        currentLoggerName_ = "console";
    }
    else if (key == "file") {
        setLogger(std::make_unique<FileLogger>(filename));
        currentLoggerName_ = "file (" + filename + ")";
    }
    else if (key == "null" || key == "off" || key == "none") {
        setLogger(std::make_unique<NullLogger>());
        currentLoggerName_ = "null";
    }
    else {
        throw std::invalid_argument("Unknown logger type '" + type + "'. Allowed: console, file, null");
    }
    currentLogger_->setFormatter(createFormatter(currentFormatName_));
}

void LoggingProxy::setFormatterFromString(const std::string& type) {
    std::string key = toLowerString(type);
    auto fmt = createFormatter(key);
    currentFormatName_ = key;
    formatter_ = std::move(fmt);
    if (currentLogger_) {
        currentLogger_->setFormatter(createFormatter(currentFormatName_));
    }
}