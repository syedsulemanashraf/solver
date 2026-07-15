# Quick Reference Card

## Command Line Flags

### Short Flags (Recommended)
```bash
--p <bits>      # Puzzle number (e.g., --p 66)
--t <n>         # Number of threads (e.g., --t 8)
--a <type>      # Algorithm: sequential, random, bsgs (e.g., --a bsgs)
--gpu           # Enable GPU acceleration
-h              # Show help
```

### Long Flags (Also Supported)
```bash
--puzzle <bits>     # Same as --p
--threads <n>       # Same as --t
--algorithm <type>  # Same as --a
--help              # Same as -h
```

## Quick Examples

```bash
# Random search with 8 threads (fastest to type!)
./build/BitSolver --p 66 --a random --t 8

# BSGS with 16 threads
./build/BitSolver --p 66 --a bsgs --t 16

# Sequential with 4 threads
./build/BitSolver --p 66 --a sequential --t 4

# GPU mode
./build/BitSolver --p 66 --gpu

# Show help
./build/BitSolver -h
```

## Algorithm Cheat Sheet

| Flag | Algorithm | Speed | Memory | Best For |
|------|-----------|-------|--------|----------|
| `--a sequential` | Sequential | Slowest | <1MB | Testing only |
| `--a random` | Random | Medium | <1MB | Unknown key location |
| `--a bsgs` | BSGS | **FASTEST** | 500MB-5GB | Puzzle 66+ |

## Common Use Cases

### Solve Puzzle 66 (Recommended)
```bash
./build/BitSolver --p 66 --a bsgs --t 16
```

### Quick Test
```bash
./build/BitSolver --p 40 --a random --t 4
```

### Maximum Performance
```bash
# Use all CPU cores (replace 16 with your core count)
./build/BitSolver --p 66 --a bsgs --t 16
```

### Low Memory System
```bash
./build/BitSolver --p 66 --a random --t 8
```

## Tips

- ✅ Use `--a bsgs` for best performance on Puzzle 66+
- ✅ Set `--t` to your CPU core count for maximum speed
- ✅ Use `--a random` if you have limited RAM
- ✅ Both short and long flags work (use whichever you prefer)
