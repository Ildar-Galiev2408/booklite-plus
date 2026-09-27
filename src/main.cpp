#include "BinanceWebSocketClient.h"
#include "ReplayTool.h"
#include "CLIStats.h"
#include <iostream>
#include <cstdlib>

int main(int argc, char* argv[]) {
    std::cout << "📘 Starting BookLite+ Mode" << std::endl;

    if (argc < 2) {
        std::cerr << "Usage:\n"
                  << "  BookLite live\n"
                  << "  BookLite replay <log_path> [speed=1.0]\n"
                  << "  BookLite stats <log_path>\n";
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "live") {
        BinanceWebSocketClient client;
        client.connect();
    }
    else if (mode == "replay") {
        if (argc < 3) {
            std::cerr << "Missing log file path for replay.\n";
            return 1;
        }
        std::string logPath = argv[2];
        double speed = (argc >= 4) ? std::atof(argv[3]) : 1.0;

        ReplayTool engine(logPath, speed);
        engine.replay();
    }
    else if (mode == "stats") {
        if (argc < 3) {
            std::cerr << "Missing log file path for stats.\n";
            return 1;
        }
        CLIStats stats(argv[2]);
        stats.printStats();
    }
    else {
        std::cerr << "Unknown mode: " << mode << "\n";
        return 1;
    }

    return 0;
}
