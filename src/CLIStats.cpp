#include "CLIStats.h"
#include "OrderBook.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include "json.hpp"

using json = nlohmann::json;

CLIStats::CLIStats(const std::string& logPath) : logFile(logPath) {
    if (!logFile.is_open()) {
        throw std::runtime_error("Failed to open log file for stats.");
    }
}

void CLIStats::printStats() {
    OrderBook book;
    std::string line;

    // Reconstruct order book from logged events
    while (std::getline(logFile, line)) {
        auto event = json::parse(line);
        book.processUpdate(event);
    }

    double bestBid = book.getBestBid();
    double bestAsk = book.getBestAsk();
    double spread = bestAsk - bestBid;
    double depthBid = book.getDepth("bid", 5);
    double depthAsk = book.getDepth("ask", 5);
    double imbalance = (depthBid - depthAsk) / (depthBid + depthAsk);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Final Book Stats:\n";
    std::cout << "   Spread     : " << spread << "\n";
    std::cout << "   Depth (Bid): " << depthBid << "\n";
    std::cout << "   Depth (Ask): " << depthAsk << "\n";
    std::cout << "   Imbalance  : " << imbalance << "\n";
}
