#pragma once
#include <string>

struct AppConfig {
    std::string puzzlesFile = "data/puzzles.csv";
    int threads = 4;
    bool useGPU = false;
    std::string checkpointFile = "checkpoint.json";
    
    // Additional parameters like puzzle ID to solve
    int targetPuzzleBits = 66;
    
    // Search algorithm: "sequential", "random", "bsgs"
    std::string searchAlgorithm = "random"; // Default to random for better performance
};

class Config {
public:
    static AppConfig load(int argc, char** argv);
};
