#include "OrderBook.h"

#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
double parseLevelValue(const nlohmann::json& value) {
    if (value.is_string()) {
        return std::stod(value.get<std::string>());
    }
    if (value.is_number()) {
        return value.get<double>();
    }
    throw std::invalid_argument("Order-book level must be numeric or a numeric string");
}
}

OrderBook::OrderBook() = default;

void OrderBook::processUpdate(const nlohmann::json& update) {
    if (!update.contains("b") || !update.contains("a")) {
        return;
    }

    for (const auto& bid : update["b"]) {
        updateBid(parseLevelValue(bid.at(0)), parseLevelValue(bid.at(1)));
    }

    for (const auto& ask : update["a"]) {
        updateAsk(parseLevelValue(ask.at(0)), parseLevelValue(ask.at(1)));
    }
}

void OrderBook::replaceSnapshot(const nlohmann::json& snapshot) {
    if (!snapshot.contains("bids") || !snapshot.contains("asks")) {
        throw std::invalid_argument("Snapshot is missing bids or asks");
    }

    std::map<double, double, std::greater<>> newBids;
    std::map<double, double> newAsks;

    for (const auto& bid : snapshot["bids"]) {
        const double price = parseLevelValue(bid.at(0));
        const double qty = parseLevelValue(bid.at(1));
        if (qty > 0.0) {
            newBids[price] = qty;
        }
    }

    for (const auto& ask : snapshot["asks"]) {
        const double price = parseLevelValue(ask.at(0));
        const double qty = parseLevelValue(ask.at(1));
        if (qty > 0.0) {
            newAsks[price] = qty;
        }
    }

    std::lock_guard<std::mutex> lock(mutex);
    bids.swap(newBids);
    asks.swap(newAsks);
}

void OrderBook::clear() {
    std::lock_guard<std::mutex> lock(mutex);
    bids.clear();
    asks.clear();
}

void OrderBook::updateBid(double price, double quantity) {
    std::lock_guard<std::mutex> lock(mutex);
    if (quantity == 0.0) {
        bids.erase(price);
    } else {
        bids[price] = quantity;
    }
}

void OrderBook::updateAsk(double price, double quantity) {
    std::lock_guard<std::mutex> lock(mutex);
    if (quantity == 0.0) {
        asks.erase(price);
    } else {
        asks[price] = quantity;
    }
}

void OrderBook::printTopLevels(int depth) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::cout << "\n--- Top " << depth << " Levels ---\n";
    std::cout << "ASKS:\n";
    int count = 0;
    for (auto it = asks.begin(); it != asks.end() && count < depth; ++it, ++count) {
        std::cout << std::fixed << std::setprecision(2) << it->first << " : " << it->second << "\n";
    }

    std::cout << "BIDS:\n";
    count = 0;
    for (auto it = bids.begin(); it != bids.end() && count < depth; ++it, ++count) {
        std::cout << std::fixed << std::setprecision(2) << it->first << " : " << it->second << "\n";
    }
}

double OrderBook::getBestBid() const {
    std::lock_guard<std::mutex> lock(mutex);
    return bids.empty() ? 0.0 : bids.begin()->first;
}

double OrderBook::getBestAsk() const {
    std::lock_guard<std::mutex> lock(mutex);
    return asks.empty() ? 0.0 : asks.begin()->first;
}

std::vector<std::pair<double, double>> OrderBook::getTopBids(int depth) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<std::pair<double, double>> top;
    int count = 0;
    for (auto it = bids.begin(); it != bids.end() && count < depth; ++it, ++count) {
        top.emplace_back(it->first, it->second);
    }
    return top;
}

std::vector<std::pair<double, double>> OrderBook::getTopAsks(int depth) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<std::pair<double, double>> top;
    int count = 0;
    for (auto it = asks.begin(); it != asks.end() && count < depth; ++it, ++count) {
        top.emplace_back(it->first, it->second);
    }
    return top;
}

double OrderBook::getDepth(const std::string& side, int levels) const {
    std::lock_guard<std::mutex> lock(mutex);
    double depth = 0.0;

    if (side == "bid") {
        int count = 0;
        for (const auto& [price, qty] : bids) {
            (void)price;
            depth += qty;
            if (++count >= levels) break;
        }
    } else if (side == "ask") {
        int count = 0;
        for (const auto& [price, qty] : asks) {
            (void)price;
            depth += qty;
            if (++count >= levels) break;
        }
    }

    return depth;
}
