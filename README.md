# Ember

Ember is a modular C++20 3D game engine designed for high-performance rendering and simulation.

# Design

- Explicit ownership, resource lifetimes and synchronization.
- Memory budgets defined at boot, with allocations grouped by lifetime.
- Fiber-based job scheduling
- Data-oriented storage and batch processing on hot paths.

# Building

Requires CMake 4.3+, Ninja, a C++20 toolchain, and SDL3's platform dependencies.

From the Ember directory:

```sh
git submodule update --init --recursive
cmake --preset debug
cmake --build --preset debug
```

Use `release` instead of `debug` for a release build.
