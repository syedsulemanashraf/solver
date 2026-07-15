# Algorithm Performance Comparison

## Overview

This document compares the three search algorithms implemented in BitSolver.

## Complexity Analysis

| Algorithm | Time Complexity | Space Complexity | Best Use Case |
|-----------|----------------|------------------|---------------|
| Sequential | O(N) | O(1) | Small ranges, testing |
| Random | O(N) probabilistic | O(1) | Unknown key location |
| BSGS | O(√N) | O(√N) | Known ranges, systematic search |

## Practical Example: Puzzle 66

**Range**: 2^65 to 2^66 (total: 2^65 keys ≈ 36.9 quintillion keys)

### Sequential Search
- **Operations needed**: 2^65 (worst case)
- **At 10 MH/s**: ~117 billion years
- **Memory**: < 1 MB

### Random Search
- **Operations needed**: Variable (probabilistic)
- **Expected time**: Same as sequential on average, but can find quickly if lucky
- **At 10 MH/s**: Could find in minutes or years (depends on luck)
- **Memory**: < 1 MB

### BSGS Algorithm
- **Operations needed**: 2 × √(2^65) = 2 × 2^32.5 ≈ 12 billion operations
- **At 10 MH/s**: ~20 minutes (theoretical, with optimizations)
- **Memory**: ~600 MB - 5 GB (depending on baby step size)

## Speed Improvement

**BSGS vs Sequential**: 
- For 2^65 range: **~6 billion times faster**
- For 2^70 range: **~32 billion times faster**

## Memory Requirements

### Baby Step Table Size

| Range | Baby Steps | Memory (approx) |
|-------|-----------|-----------------|
| 2^40 | 2^20 (1M) | ~50 MB |
| 2^50 | 2^25 (33M) | ~1.6 GB |
| 2^60 | 2^30 (1B) | ~50 GB |
| 2^66 | 2^33 (8.6B) | ~430 GB |

**Note**: The implementation uses a practical baby step size (default 10M-100M) to balance speed and memory usage.

## Recommendations

### For Puzzle 66
```bash
# Best: BSGS with maximum threads
./build/BitSolver --p 66 --a bsgs --t 16

# Alternative: Random (if limited memory)
./build/BitSolver --p 66 --a random --t 16
```

### For Puzzle 70+
```bash
# BSGS is essential for these larger puzzles
./build/BitSolver --p 70 --a bsgs --t 16
```

### For Testing/Small Ranges
```bash
# Sequential is fine for small ranges
./build/BitSolver --p 40 --a sequential --t 4
```

## Real-World Performance

### Factors Affecting Speed

1. **CPU Performance**
   - Single-core speed matters for sequential operations
   - Multi-threading helps with parallelization

2. **Memory Speed**
   - BSGS benefits from fast RAM for table lookups
   - L3 cache size affects baby step table performance

3. **Implementation Optimizations**
   - libsecp256k1 provides optimized elliptic curve operations
   - Point addition using tweak_add is faster than full multiplication

## Theoretical vs Practical

**Important Note**: While BSGS has O(√N) complexity, practical implementation has overhead:

- Hash160 computation for each check
- Memory access latency for table lookups
- Context switching for multi-threading

**Realistic expectations**:
- Sequential: 1-10 MH/s per core
- Random: 1-10 MH/s per core  
- BSGS: Effective speedup of 1000x-100,000x for large ranges (depending on baby step size)

## Conclusion

- **Use BSGS** for systematic search of known ranges (Puzzle 66+)
- **Use Random** for probabilistic search or when memory is limited
- **Use Sequential** only for testing or very small ranges

The BSGS algorithm is a game-changer for Bitcoin puzzle solving, making previously impossible searches feasible.
