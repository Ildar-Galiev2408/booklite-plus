#ifndef CLI_STATS_H
#define CLI_STATS_H

#include <string>
#include <fstream>

class CLIStats {
public:
    explicit CLIStats(const std::string& logPath);
    void printStats();

private:
    std::ifstream logFile;
};

#endif // CLI_STATS_H
