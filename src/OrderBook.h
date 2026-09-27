#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
#include "json.hpp"

class OrderBook {
public:
    OrderBook();

    void processUpdate(const nlohmann::json& update);
    void replaceSnapshot(const nlohmann::json& snapshot);
    void clear();

    double getBestBid() const;
    double getBestAsk() const;
    double getDepth(const std::string& side, int levels) const;
    void updateBid(double price, double qty);
    void updateAsk(double price, double qty);
    void printTopLevels(int levels = 5) const;

private:
    std::map<double, double, std::greater<>> bids;
    std::map<double, double> asks;
    mutable std::mutex mutex;

    std::vector<std::pair<double, double>> getTopBids(int levels) const;
    std::vector<std::pair<double, double>> getTopAsks(int levels) const;
};

#endif // ORDER_BOOK_H
