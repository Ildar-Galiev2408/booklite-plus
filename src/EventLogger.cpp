#include "EventLogger.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <mutex>
#include <sstream>

EventLogger::EventLogger(const std::string& filePath) {
    outFile.open(filePath, std::ios::app);
    if (!outFile.is_open()) {
        throw std::runtime_error("Failed to open event log file.");
    }
}

EventLogger::~EventLogger() {
    if (outFile.is_open()) {
        outFile.close();
    }
}

void EventLogger::log(const nlohmann::json& event) {
    if (!outFile.is_open()) return;

    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::gmtime(&t);

    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");

    nlohmann::json enriched = event;
    enriched["timestamp"] = ss.str();

    std::lock_guard<std::mutex> lock(logMutex);
    outFile << enriched.dump() << std::endl;
}
