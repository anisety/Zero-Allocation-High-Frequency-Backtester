# Zero-Allocation-High-Frequency-Backtester
Hybrid C++20 / Python event-driven backtester with Pybind11.

## Key Features

- C++ core event loop + data ingestion in C++20.
- Historical ticks loaded in a pre-allocated arena (no heap allocations in run loop).
- `TickEvent`, `OrderEvent` types exposed to Python.
- Python strategy callback `on_tick(price, volume, raw_view)`.
- Minimal C++ <-> Python transition.

## Build with CMake (recommended)

```bash
mkdir -p build && cd build
cmake ..
make -j
python -c "import hft_backtester; print('ok')"
python ../example_strategy.py
```

## Example Usage

`example_strategy.py` targets SMA crossover and prints buys/sells.

## Notes

- `Backtester::load_csv` pre-allocates ticks and reads file into `TickEvent[]`.
- `Backtester::run` loops through ticks and calls Python strategy callback.
- The callback gets both primitives and a zero-copy raw buffer view from C++.
