# Ride Pooling Route Matching

A self-contained C++17 project that models ride pooling on a weighted road grid. It computes shortest paths, checks rider and driver pickup feasibility, and assigns riders to drivers under seat-capacity constraints.

## Requirements

- A C++17 compiler
- CMake 3.12 or newer (optional)

## Build and run

### Linux or macOS

```sh
./build.sh
./build/ride test
./build/ride solve data/scenario.txt
```

### Windows PowerShell

```powershell
.\build.ps1
.\build\ride.exe test
.\build\ride.exe solve data/scenario.txt
```

To build with CMake, configure and build from this directory, then run the `ride` executable with `test` or `solve data/scenario.txt`.

## Project structure

- `src/` — command-line entry point
- `include/` — graph, shortest-path, matching, and flow components
- `tests/` — correctness tests
- `data/scenario.txt` — editable sample scenario
- `build.sh`, `build.ps1` — compiler build scripts
- `CMakeLists.txt` — optional CMake and CTest configuration
