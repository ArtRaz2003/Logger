#include "Logger.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <stdexcept>

Logger::Logger(const std::string& filename, LogLevel defaultLevel)
    : m_filename(filename), m_defaultLevel(defaultLevel), m_running(true) 
{
    m_file.open(filename, std::ios::app);
    if (!m_file.is_open()) {
        throw std::runtime_error("Failed to open log file: " + filename);
    }
    // Запуск отдельного потока для обработки очереди записи
    m_workerThread = std::thread(&Logger::processQueue, this);
}

Logger::~Logger() {
    m_running = false;
    m_cv.notify_one();
    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }
    if (m_file.is_open()) {
        m_file.close();
    }
}

void Logger::setLevel(LogLevel level) {
    m_defaultLevel = level;
}

void Logger::log(LogLevel level, const std::string& message) {
    // Сообщения с уровнем ниже заданного не обрабатываются
    if (level < m_defaultLevel.load()) {
        return;
    }

    // Потокобезопасное добавление в очередь
    std::lock_guard<std::mutex> lock(m_mutex);
    m_queue.push({level, message});
    m_cv.notify_one();
}

std::string Logger::levelToString(LogLevel level) const {
    switch(level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::ERROR: return "ERROR";
        default: return "UNKWN";
    }
}

std::string Logger::currentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

void Logger::processQueue() {
    while (m_running.load() || !m_queue.empty()) {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this]() { 
            return !m_queue.empty() || !m_running.load(); 
        });

        // Пакетная обработка очереди
        while (!m_queue.empty()) {
            auto entry = m_queue.front();
            m_queue.pop();
            
            // Отпускаем мьютекс на время операций I/O (записи в файл)
            lock.unlock(); 

            if (m_file.is_open()) {
                m_file << "[" << currentTimestamp() << "] "
                       << "[" << levelToString(entry.level) << "] "
                       << entry.message << "\n";
                m_file.flush(); // Гарантируем запись на диск
                
                if (m_file.fail()) {
                    std::cerr << "Error writing to log file." << std::endl;
                    m_file.clear(); // Пытаемся сбросить флаг ошибки
                }
            }
            
            // Возвращаем лок для следующей итерации очереди
            lock.lock(); 
        }
    }
}
