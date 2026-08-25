#pragma once

#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <fstream>
#include <atomic>

// Уровни важности сообщений
enum class LogLevel {
    DEBUG = 0,
    INFO,
    ERROR
};

class Logger {
public:
    // Инициализация: имя файла и уровень логирования по умолчанию
    Logger(const std::string& filename, LogLevel defaultLevel);
    ~Logger();

    // Запрет копирования и перемещения (синглтон-подобное поведение на экземпляр)
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    // Смена уровня важности в рантайме
    void setLevel(LogLevel level);

    // Добавление сообщения в очередь на запись
    void log(LogLevel level, const std::string& message);

private:
    struct LogEntry {
        LogLevel level;
        std::string message;
    };

    // Метод, выполняющийся в отдельном потоке
    void processQueue();
    
    // Вспомогательные утилиты
    std::string levelToString(LogLevel level) const;
    std::string currentTimestamp() const;

    std::string m_filename;
    std::atomic<LogLevel> m_defaultLevel;
    std::ofstream m_file;

    // Элементы для многопоточности
    std::queue<LogEntry> m_queue;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::atomic<bool> m_running;
    std::thread m_workerThread;
};
