#!/bin/bash

# BitSolver Algorithm Comparison Demo
# This script demonstrates the different search algorithms

echo "╔════════════════════════════════════════════════════════════════╗"
echo "║         BitSolver - Algorithm Comparison Demo                 ║"
echo "╚════════════════════════════════════════════════════════════════╝"
echo ""

echo "Available Algorithms:"
echo ""
echo "1. SEQUENTIAL SEARCH"
echo "   ├─ Complexity: O(N)"
echo "   ├─ Memory: < 1 MB"
echo "   ├─ Speed: Slowest"
echo "   └─ Use case: Small ranges, testing"
echo ""

echo "2. RANDOM SEARCH"
echo "   ├─ Complexity: O(N) probabilistic"
echo "   ├─ Memory: < 1 MB"
echo "   ├─ Speed: Medium (can be very fast with luck)"
echo "   └─ Use case: Unknown key location"
echo ""

echo "3. BSGS (Baby-Step Giant-Step)"
echo "   ├─ Complexity: O(√N)"
echo "   ├─ Memory: 500 MB - 5 GB"
echo "   ├─ Speed: FASTEST (billions of times faster)"
echo "   └─ Use case: Systematic search, Puzzle 66+"
echo ""

echo "════════════════════════════════════════════════════════════════"
echo "Performance Comparison for Puzzle 66 (2^65 keys)"
echo "════════════════════════════════════════════════════════════════"
echo ""

echo "Algorithm      | Operations    | Time @ 10MH/s      | Speedup"
echo "---------------|---------------|--------------------|-----------------"
echo "Sequential     | 2^65          | 117 billion years  | 1x (baseline)"
echo "Random         | Variable      | Minutes to years   | Probabilistic"
echo "BSGS           | 2×2^32.5      | ~20 minutes*       | ~6 billion x"
echo ""
echo "* Theoretical with optimizations"
echo ""

echo "════════════════════════════════════════════════════════════════"
echo "Quick Start Commands"
echo "════════════════════════════════════════════════════════════════"
echo ""

echo "# Show help"
echo "./build/BitSolver --help"
echo ""

echo "# Use Random Search (default, good for most cases)"
echo "./build/BitSolver --p 66 --a random --t 8"
echo ""

echo "# Use BSGS (fastest for systematic search)"
echo "./build/BitSolver --p 66 --a bsgs --t 8"
echo ""

echo "# Use Sequential (for comparison/testing)"
echo "./build/BitSolver --p 66 --a sequential --t 8"
echo ""

echo "════════════════════════════════════════════════════════════════"
echo "Recommendations"
echo "════════════════════════════════════════════════════════════════"
echo ""

echo "✓ For Puzzle 66+: Use BSGS algorithm"
echo "✓ For unknown key location: Use Random algorithm"
echo "✓ Maximize threads: Set --threads to your CPU core count"
echo "✓ For testing: Use Sequential on smaller puzzles"
echo ""

echo "════════════════════════════════════════════════════════════════"
echo ""

# Check if BitSolver exists
if [ -f "./build/BitSolver" ]; then
    echo "✓ BitSolver is built and ready to use!"
    echo ""
    echo "Run with: ./build/BitSolver --help"
else
    echo "⚠ BitSolver not found. Build it first:"
    echo ""
    echo "  cd build"
    echo "  cmake .."
    echo "  make -j4"
fi

echo ""
