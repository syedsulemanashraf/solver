#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <csignal>
#include <iomanip>
#include <fstream>

#include "Config.hpp"
#include "CSVParser.hpp"
#include "CPUSolver.hpp"
#include "RandomSolver.hpp"
#include "BSGSSolver.hpp"
#ifdef USE_CUDA
#include "CUDASolver.hpp"
#endif
#include "GPUSolver.hpp"
#include "Utils.hpp"

// Global stop flag for signal
std::atomic<bool> g_Running(true);

void signalHandler(int signum) {
    g_Running = false;
    std::cout << "\nStopping..." << std::endl;
}

int main(int argc, char** argv) {
    auto config = Config::load(argc, argv);
    
    std::cout << "BitSolver v1.0" << std::endl;
    std::cout << "Loading puzzles from " << config.puzzlesFile << "..." << std::endl;
    
    auto puzzles = CSVParser::parse(config.puzzlesFile);
    Puzzle* target = nullptr;
    
    for(auto& p : puzzles) {
        if(p.bits == config.targetPuzzleBits) {
            target = &p;
            break;
        }
    }
    
    if(!target) {
        std::cerr << "Puzzle " << config.targetPuzzleBits << " not found!" << std::endl;
        return 1;
    }
    
    std::cout << "Target: Puzzle " << target->bits << " (" << target->btc_value << " BTC)" << std::endl;
    std::cout << "Range: " << Utils::uint128ToString(target->range_min) << " - " 
              << Utils::uint128ToString(target->range_max) << std::endl;
    std::cout << "Target Hash160: " << target->hash160 << std::endl;
    
    // Create Solver
    std::unique_ptr<Solver> solver;
    if(config.useGPU) {
#ifdef USE_CUDA
         solver = std::make_unique<CUDASolver>();
         std::cout << "Using CUDA Solver" << std::endl;
#else
        solver = std::make_unique<GPUSolver>();
        std::cout << "Using GPU Solver (OpenCL Fallback)" << std::endl;
#endif
    } else {
        // CPU Solver with algorithm selection
        if (config.searchAlgorithm == "bsgs") {
            solver = std::make_unique<BSGSSolver>();
            std::cout << "Using BSGS Algorithm (Baby-Step Giant-Step) - O(sqrt(N)) complexity" << std::endl;
        } else if (config.searchAlgorithm == "random") {
            solver = std::make_unique<RandomSolver>();
            std::cout << "Using Random Search Algorithm" << std::endl;
        } else {
            solver = std::make_unique<CPUSolver>();
            std::cout << "Using Sequential Search Algorithm" << std::endl;
        }
        std::cout << "CPU Threads: " << config.threads << std::endl;
    }
    
    // Setup targets
    std::vector<std::string> targets = { target->hash160 };
    solver->setTargets(targets);
    
    solver->setCallback([](TargetResult res) {
        std::cout << "\n!!! FOUND PRIVATE KEY !!!" << std::endl;
        std::cout << "Key (Decimal): " << Utils::uint128ToString(res.privateKey) << std::endl;
        // Hex print would need helper
        std::cout << "Hash160: " << res.hash160 << std::endl;
        
        // Save to file
        std::ofstream out("found_keys.txt", std::ios::app);
        out << "Key: " << Utils::uint128ToString(res.privateKey) << " Hash: " << res.hash160 << "\n";
        out.close();
        
        g_Running = false; 
    });
    
    // Handle Ctrl+C
    std::signal(SIGINT, signalHandler);
    
    // Start Solver in background thread
    std::thread solverThread([&]() {
        solver->start(config.threads, target->range_min, target->range_max);
    });
    
    // Statistics Loop
    auto startTime = std::chrono::steady_clock::now();
    uint64_t lastHashes = 0;
    
    while(g_Running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // Get current hash count from solver
        uint64_t currentHashes = solver->getHashes();
        
        auto now = std::chrono::steady_clock::now();
        double elapsed = std::chrono::duration<double>(now - startTime).count();
        double speed = (currentHashes - lastHashes) / 1.0; // Hashes per sec (approx since 1s sleep)
        // Better: Total / TotalTime
        double avgSpeed = currentHashes / elapsed;
        
        lastHashes = currentHashes;
        
        // Calculate ETA
        // Remaining keys
        uint128_t totalKeys = target->range_max - target->range_min;
        // This math is tricky with double precision for 128 bit. 
        // Just show Speed (MKeys/s) and Total Checked.
        
        // 128 bit to double is messy, let's approximate
        double progressPercent = 0.0; // TODO handling
        
        std::cout << "\rSpeed: " << std::fixed << std::setprecision(2) << (speed / 1000000.0) << " MH/s" 
                  << " | Total: " << (currentHashes / 1000000.0) << " M" 
                  << " | Time: " << (int)elapsed << "s" << std::flush;
                  
        // Check if solver finished (thread joinable check logic needed if it stops by itself)
    }
    
    solver->stop();
    if(solverThread.joinable()) solverThread.join();
    
    std::cout << "\nExited." << std::endl;
    return 0;
}
