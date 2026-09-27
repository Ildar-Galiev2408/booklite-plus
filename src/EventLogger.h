#ifndef EVENT_LOGGER_H
#define EVENT_LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include "json.hpp"

class EventLogger {
public:
    explicit EventLogger(const std::string& filePath);
    ~EventLogger();

    void log(const nlohmann::json& event);

private:
    std::ofstream outFile;
    std::mutex logMutex;
};

#endif // EVENT_LOGGER_H
