#pragma once
#include <fstream>
#include <iomanip>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <type_traits>
#include "Lab1Adapter.h"
#include "Warehouse.h"

// Уровни логирования
enum class LogLevel {
    INFO,
    WARNING,
    ERROR,
    ALERT
};

std::string logLevelToString(LogLevel level);

// Структура события логирования
struct LogEvent {
    std::string timestamp;
    LogLevel level = LogLevel::INFO;
    std::string source;   // "USER", "ORDER", "PRICE", "WAREHOUSE", "ERROR"
    std::string message;

    LogEvent() = default;
    LogEvent(LogLevel lvl, std::string src, std::string msg, std::string ts = getCurrentTimestamp());

    static std::string getCurrentTimestamp();
};

// Перегрузка оператора вывода operator<< для класса Product из ЛР №1
inline std::ostream& operator<<(std::ostream& os, const Product& product) {
    std::ios_base::fmtflags flags = os.flags();
    std::streamsize prec = os.precision();
    os << std::fixed << std::setprecision(2)
        << "Product[ID=" << product.getId()
        << ", Name='" << product.getName() << "'"
        << ", Category=" << Lab1Adapter::getProductCategory(product)
        << ", Price=" << Lab1Adapter::priceToRubles(product.getPrice()) << " rub"
        << ", Weight=" << Lab1Adapter::weightToKg(product.getWeight()) << " kg"
        << ", Stock=" << Lab1Adapter::getProductQuantity(product) << "]";
    os.flags(flags);
    os.precision(prec);
    return os;
}

// Шаблонный помощник: корректно отбрасывает неактивную ветку if constexpr в C++17
template <typename T>
inline void printWarehouseElement(std::ostream& os, const T& item) {
    if constexpr (std::is_pointer_v<T> ||
        std::is_same_v<T, std::unique_ptr<Product>> ||
        std::is_same_v<T, std::shared_ptr<Product>>) {
        if (item) {
            os << *item;
        }
    }
    else {
        os << item;
    }
}

// Перегрузка оператора вывода operator<< для класса Warehouse из ЛР №1
inline std::ostream& operator<<(std::ostream& os, const Warehouse& warehouse) {
    os << "Warehouse[";
    bool first = true;
    for (const auto& item : warehouse) {
        if (!first) {
            os << ", ";
        }
        first = false;
        printWarehouseElement(os, item);
    }
    os << "]";
    return os;
}

// Универсальная обёртка для получения строкового представления через operator<<
template <typename T>
inline std::string toLogString(const T& obj) {
    std::ostringstream oss;
    oss << obj;
    return oss.str();
}

// --- Паттерн «Адаптер» (Adapter): форматирование событий ---

class ILogFormatter {
public:
    virtual ~ILogFormatter() = default;
    virtual std::string format(const LogEvent& event) const = 0;
};

class TextFormatter : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
};

class JsonFormatter : public ILogFormatter {
private:
    static std::string escapeJson(const std::string& str);
    static std::string toIsoTimestamp(const std::string& ts);

public:
    std::string format(const LogEvent& event) const override;
};

class CsvFormatter : public ILogFormatter {
private:
    static std::string sanitizeCsvField(const std::string& str);

public:
    std::string format(const LogEvent& event) const override;
};

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type);

// --- Базовый интерфейс логгеров и конкретные реализации ---

class ILogger {
public:
    virtual ~ILogger() = default;
    virtual void log(const LogEvent& event) = 0;
    virtual void writeFormatted(const std::string& formattedLine) = 0;
    virtual void setFormatter(std::unique_ptr<ILogFormatter> formatter) = 0;
    virtual bool isNull() const { return false; }
};

class ConsoleLogger : public ILogger {
private:
    std::unique_ptr<ILogFormatter> formatter_;

public:
    ConsoleLogger();
    void log(const LogEvent& event) override;
    void writeFormatted(const std::string& formattedLine) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
};

// Файловый логгер с управлением ресурсом по идиоме RAII
class FileLogger : public ILogger {
private:
    std::string filename_;
    std::ofstream file_;
    std::unique_ptr<ILogFormatter> formatter_;

public:
    explicit FileLogger(const std::string& filename);
    ~FileLogger() override;

    // Запрет копирования владельца открытого файлового дескриптора
    FileLogger(const FileLogger&) = delete;
    FileLogger& operator=(const FileLogger&) = delete;

    const std::string& getFilename() const { return filename_; }

    void log(const LogEvent& event) override;
    void writeFormatted(const std::string& formattedLine) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
};

class NullLogger : public ILogger {
public:
    void log(const LogEvent& event) override;
    void writeFormatted(const std::string& formattedLine) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    bool isNull() const override { return true; }
};

// --- Паттерн «Прокси» (Proxy): динамическое переключение логгера и формата ---

class LoggingProxy : public ILogger {
private:
    std::unique_ptr<ILogger> currentLogger_;
    std::unique_ptr<ILogFormatter> formatter_;
    std::string currentLoggerName_ = "console";
    std::string currentFormatName_ = "text";

public:
    LoggingProxy();

    void log(const LogEvent& event) override;
    void writeFormatted(const std::string& formattedLine) override;

    void setLogger(std::unique_ptr<ILogger> logger);
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;

    void setLoggerFromString(const std::string& type, const std::string& filename = "shop_logs.txt");
    void setFormatterFromString(const std::string& type);

    const std::string& getCurrentLoggerName() const { return currentLoggerName_; }
    const std::string& getCurrentFormatName() const { return currentFormatName_; }
};