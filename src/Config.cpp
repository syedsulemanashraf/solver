#include "Config.hpp"
#include <iostream>
#include <vector>

AppConfig Config::load(int argc, char** argv) {
    AppConfig cfg;
    std::vector<std::string> args(argv, argv + argc);
    for(size_t i=1; i<args.size(); ++i) {
        if((args[i] == "--threads" || args[i] == "--t") && i+1 < args.size()) {
            cfg.threads = std::stoi(args[i+1]);
            i++;
        } else if(args[i] == "--gpu") {
            cfg.useGPU = true;
        } else if((args[i] == "--puzzle" || args[i] == "--p") && i+1 < args.size()) {
            cfg.targetPuzzleBits = std::stoi(args[i+1]);
            i++;
        } else if((args[i] == "--algorithm" || args[i] == "--a") && i+1 < args.size()) {
            cfg.searchAlgorithm = args[i+1];
            i++;
        } else if(args[i] == "--help" || args[i] == "-h") {
            std::cout << "BitSolver - Bitcoin Puzzle Solver\n\n";
            std::cout << "Usage: " << args[0] << " [options]\n\n";
            std::cout << "Options:\n";
            std::cout << "  --p, --puzzle <bits>       Target puzzle number (default: 66)\n";
            std::cout << "  --t, --threads <n>         Number of CPU threads (default: 4)\n";
            std::cout << "  --a, --algorithm <type>    Search algorithm: sequential, random, bsgs (default: random)\n";
            std::cout << "  --gpu                      Use GPU acceleration\n";
            std::cout << "  -h, --help                 Show this help message\n\n";
            std::cout << "Algorithms:\n";
            std::cout << "  sequential - Linear search from start to end (slowest)\n";
            std::cout << "  random     - Random sampling (good for unknown key location)\n";
            std::cout << "  bsgs       - Baby-Step Giant-Step (fastest for known range, O(sqrt(N)))\n\n";
            std::cout << "Examples:\n";
            std::cout << "  " << args[0] << " --p 66 --a random --t 8\n";
            std::cout << "  " << args[0] << " --p 66 --a bsgs --t 16\n";
            exit(0);
        }
    }
    return cfg;
}
