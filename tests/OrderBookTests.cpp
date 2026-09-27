#include "OrderBook.h"
#include "json.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using nlohmann::json;

namespace {
int failures = 0;

void expectNear(double actual, double expected, const std::string& message) {
    if (std::fabs(actual - expected) > 1e-9) {
        std::cerr << "FAIL: " << message << " (expected " << expected
                  << ", got " << actual << ")\n";
        ++failures;
    }
}

void testUpdateAndDelete() {
    OrderBook book;
    book.processUpdate(json::parse(R"({
        "b": [["100.0", "2.0"], ["99.0", "1.0"]],
        "a": [["101.0", "3.0"], ["102.0", "4.0"]]
    })"));

    expectNear(book.getBestBid(), 100.0, "best bid after insert");
    expectNear(book.getBestAsk(), 101.0, "best ask after insert");
    expectNear(book.getDepth("bid", 2), 3.0, "two-level bid depth");

    book.processUpdate(json::parse(R"({
        "b": [["100.0", "0.0"]],
        "a": [["101.0", "0.0"]]
    })"));

    expectNear(book.getBestBid(), 99.0, "zero quantity removes bid level");
    expectNear(book.getBestAsk(), 102.0, "zero quantity removes ask level");
}

void testSnapshotReplacementClearsStaleLevels() {
    OrderBook book;
    book.updateBid(90.0, 5.0);
    book.updateAsk(110.0, 5.0);

    const json snapshot = json::parse(R"({
        "lastUpdateId": 42,
        "bids": [["100.0", "1.5"], ["99.5", "2.0"]],
        "asks": [["100.5", "1.0"], ["101.0", "2.5"]]
    })");

    book.replaceSnapshot(snapshot);

    expectNear(book.getBestBid(), 100.0, "snapshot replaces stale bids");
    expectNear(book.getBestAsk(), 100.5, "snapshot replaces stale asks");
    expectNear(book.getDepth("bid", 10), 3.5, "snapshot bid depth excludes stale levels");
    expectNear(book.getDepth("ask", 10), 3.5, "snapshot ask depth excludes stale levels");
}

void testBestPriceOrdering() {
    OrderBook book;
    book.updateBid(100.0, 1.0);
    book.updateBid(101.0, 1.0);
    book.updateBid(99.0, 1.0);
    book.updateAsk(103.0, 1.0);
    book.updateAsk(102.0, 1.0);
    book.updateAsk(104.0, 1.0);

    expectNear(book.getBestBid(), 101.0, "bids sorted descending");
    expectNear(book.getBestAsk(), 102.0, "asks sorted ascending");
}
}

int main() {
    testUpdateAndDelete();
    testSnapshotReplacementClearsStaleLevels();
    testBestPriceOrdering();

    if (failures != 0) {
        std::cerr << failures << " test(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All OrderBook tests passed.\n";
    return EXIT_SUCCESS;
}
