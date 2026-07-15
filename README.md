# BitSolver - Bitcoin Puzzle Solver

A high-performance Bitcoin puzzle solver with multiple search algorithms including BSGS (Baby-Step Giant-Step) for dramatically faster key finding.

## Features

- **Multiple Search Algorithms**:
  - **Sequential**: Linear search from start to end (slowest, O(N))
  - **Random**: Random sampling across the range (good for unknown key locations)
  - **BSGS**: Baby-Step Giant-Step algorithm (fastest, O(sqrt(N)) complexity)

- **Multi-threaded CPU support**
- **GPU acceleration** (CUDA/OpenCL)
- **libsecp256k1 integration** for fast elliptic curve operations
- **Bloom filter** for efficient target matching

## Build

```bash
mkdir -p build
cd build
cmake ..
make -j4
```

## Usage

### Basic Usage

```bash
# Run with default settings (Random algorithm, puzzle 66, 4 threads)
./build/BitSolver

# Specify puzzle number
./build/BitSolver --p 66

# Specify number of threads
./build/BitSolver --t 8
```

### Algorithm Selection

```bash
# Use Random Search (default - good for unknown key location)
./build/BitSolver --a random --t 8

# Use BSGS (fastest for known ranges - O(sqrt(N)) complexity)
./build/BitSolver --a bsgs --t 8

# Use Sequential Search (slowest - for testing)
./build/BitSolver --a sequential --t 8
```

### GPU Acceleration

```bash
# Use GPU (CUDA or OpenCL)
./build/BitSolver --gpu --p 66
```

### Help

```bash
./build/BitSolver --help
```

## Algorithm Comparison

### Sequential Search
- **Complexity**: O(N)
- **Memory**: Very low
- **Best for**: Small ranges, testing
- **Speed**: Slowest

### Random Search
- **Complexity**: O(N) average, but probabilistic
- **Memory**: Very low
- **Best for**: Unknown key location, large ranges
- **Speed**: Medium (can find keys quickly if lucky)

### BSGS (Baby-Step Giant-Step)
- **Complexity**: O(sqrt(N))
- **Memory**: O(sqrt(N)) - requires storing baby steps table
- **Best for**: Known ranges where systematic search is needed
- **Speed**: Fastest for exhaustive search

**Example**: For a 2^66 range:
- Sequential: Would need to check 2^66 keys
- BSGS: Only needs ~2^33 operations (8 billion times faster!)

## Performance Tips

1. **For Puzzle 66 and above**: Use BSGS algorithm for best performance
2. **For unknown key location**: Use Random algorithm
3. **Maximize threads**: Use `--t` equal to your CPU core count
4. **GPU acceleration**: Use `--gpu` if you have CUDA-capable GPU

## Example Commands

```bash
# Solve Puzzle 66 with BSGS (fastest)
./build/BitSolver --p 66 --a bsgs --t 16

# Solve Puzzle 66 with Random search
./build/BitSolver --p 66 --a random --t 16

# Solve Puzzle 70 with BSGS
./build/BitSolver --p 70 --a bsgs --t 16
```

## Output

Found keys are saved to `found_keys.txt` in the format:
```
Key: <decimal_private_key> Hash: <hash160>
```

## Technical Details

### BSGS Algorithm

The BSGS implementation:
1. Builds a baby-step table of size sqrt(N) containing points mG for m = 0..sqrt(N)
2. Performs giant steps of size sqrt(N), checking each against the baby-step table
3. Dramatically reduces search time from O(N) to O(sqrt(N))

Memory usage: ~50 bytes per baby step entry
- For 10M baby steps: ~500 MB
- For 100M baby steps: ~5 GB

### Random Search

- Uses cryptographically secure random number generator
- Each thread independently samples random keys
- Good probability of finding keys quickly if they're randomly distributed
- No memory overhead

## Requirements

- C++17 compiler
- CMake 3.14+
- OpenSSL 3.x
- libsecp256k1 (automatically fetched)
- Optional: CUDA toolkit for GPU acceleration

## License

MIT License
