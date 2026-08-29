#include "Logger.h"
#include <iostream>
#include <sstream>
#include <string>
#include <algorithm>

// Вспомогательная функция для парсинга уровня из строки
LogLevel parseLevel(const std::string& levelStr, LogLevel fallback) {
    std::string upperStr = levelStr;
    std::transform(upperStr.begin(), upperStr.end(), upperStr.begin(), ::toupper);
    
    if (upperStr == "DEBUG") return LogLevel::DEBUG;
    if (upperStr == "INFO") return LogLevel::INFO;
    if (upperStr == "ERROR") return LogLevel::ERROR;
    
    return fallback;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <logfile> <default_level(DEBUG|INFO|ERROR)>" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    LogLevel defaultLevel = parseLevel(argv[2], LogLevel::INFO);

    try {
        Logger logger(filename, defaultLevel);
        
        std::cout << "--- Logger Application Started ---\n";
        std::cout << "File: " << filename << "\n";
        std::cout << "Format: [<LEVEL>] <Message>\n";
        std::cout << "Example: 'ERROR system crash' or 'just an info message'\n";
        std::cout << "Command '!LEVEL <NEW>' changes default level.\n";
        std::cout << "Type 'exit' to quit.\n\n";

        std::string line;
        while (true) {
            std::cout << "> ";
            if (!std::getline(std::cin, line) || line == "exit") {
                break;
            }
            if (line.empty()) continue;

            // Обработка команды смены уровня
            if (line.rfind("!LEVEL ", 0) == 0) {
                std::string newLvl = line.substr(7);
                LogLevel nl = parseLevel(newLvl, defaultLevel);
                logger.setLevel(nl);
                std::cout << "Default level changed.\n";
                continue;
            }

            // Парсинг ввода (извлечение уровня, если он есть)
            std::istringstream iss(line);
            std::string firstWord;
            iss >> firstWord;

            std::string upperFirst = firstWord;
            std::transform(upperFirst.begin(), upperFirst.end(), upperFirst.begin(), ::toupper);

            LogLevel msgLevel = defaultLevel;
            std::string message = line;

            // Если первое слово является уровнем
            if (upperFirst == "DEBUG" || upperFirst == "INFO" || upperFirst == "ERROR") {
                msgLevel = parseLevel(upperFirst, defaultLevel);
                // Извлекаем оставшуюся часть строки как сообщение
                std::getline(iss >> std::ws, message); 
            }

            // Отправка в логгер (работает потокобезопасно и сразу возвращает управление)
            logger.log(msgLevel, message);
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
