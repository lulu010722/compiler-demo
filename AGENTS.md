# Compiler Project

## Build

```bash
cd build && cmake .. && ninja
./compiler   # runs src/main.cc
```

## Structure

- `src/main.cc` — entry point
- `include/math.h` — Vec2d, Vec2f types
- `build/` — build output (gitignored)
