#ifndef REPLAY_TOOL_H
#define REPLAY_TOOL_H

#include <string>
#include <vector>
#include <chrono>
#include "OrderBook.h"
#include "json.hpp"

class ReplayTool {
public:
    ReplayTool(const std::string& logFilePath, double speed = 1.0);
    void replay();

private:
    std::string logFilePath;
    double speedMultiplier;
    OrderBook orderBook;

    struct Event {
        std::chrono::system_clock::time_point timestamp;
        nlohmann::json data;
    };

    std::vector<Event> loadEvents();
    void applyEvent(const nlohmann::json& event);
    std::chrono::system_clock::time_point parseTimestamp(const std::string& ts);
};

#endif // REPLAY_TOOL_H
