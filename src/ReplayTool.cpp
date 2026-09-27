#include "ReplayTool.h"
#include <fstream>
#include <thread>
#include <sstream>
#include <iostream>
#include <iomanip>
#include "json.hpp"

using json = nlohmann::json;

ReplayTool::ReplayTool(const std::string& logFilePath, double speed)
    : logFilePath(logFilePath), speedMultiplier(speed) {}

std::vector<ReplayTool::Event> ReplayTool::loadEvents() {
    std::vector<Event> events;
    std::ifstream file(logFilePath);
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        try {
            json j = json::parse(line);
            if (!j.contains("timestamp")) continue;

            Event e;
            e.timestamp = parseTimestamp(j["timestamp"].get<std::string>());
            e.data = j;
            events.push_back(e);
        } catch (...) {
            continue;
        }
    }

    return events;
}

void ReplayTool::replay() {
    auto events = loadEvents();
    if (events.empty()) return;

    for (size_t i = 0; i < events.size(); ++i) {
        if (i > 0) {
            auto delay = std::chrono::duration_cast<std::chrono::milliseconds>(
                (events[i].timestamp - events[i - 1].timestamp) / speedMultiplier);
            std::this_thread::sleep_for(delay);
        }

        applyEvent(events[i].data);
    }
}

void ReplayTool::applyEvent(const json& event) {
    orderBook.processUpdate(event);
    orderBook.printTopLevels();
}

std::chrono::system_clock::time_point ReplayTool::parseTimestamp(const std::string& ts) {
    std::tm tm = {};
    std::istringstream ss(ts);
    ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
    if (ss.fail()) {
        throw std::runtime_error("Invalid timestamp format: " + ts);
    }

    auto tp = std::chrono::system_clock::from_time_t(std::mktime(&tm));
    return tp;
}
