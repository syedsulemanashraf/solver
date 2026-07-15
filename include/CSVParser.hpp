#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include "Utils.hpp"

struct Puzzle {
    int bits;
    uint128_t range_min;
    uint128_t range_max;
    std::string address;
    double btc_value;
    std::string hash160;
};

class CSVParser {
public:
    static std::vector<Puzzle> parse(const std::string& filepath) {
        std::vector<Puzzle> puzzles;
        std::ifstream file(filepath);
        std::string line;
        
        // Skip header
        std::getline(file, line);

        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string segment;
            std::vector<std::string> seglist;

            while (std::getline(ss, segment, ',')) {
                seglist.push_back(segment);
            }

            if (seglist.size() < 6) continue;

            Puzzle p;
            p.bits = std::stoi(seglist[0]);
            p.range_min = Utils::stringToUint128(seglist[1]);
            p.range_max = Utils::stringToUint128(seglist[2]);
            p.address = seglist[3];
            p.btc_value = std::stod(seglist[4]);
            p.hash160 = seglist[5]; 
            puzzles.push_back(p);
        }
        return puzzles;
    }
};
