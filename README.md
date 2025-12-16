# Custom Memory Allocator Suite (C++)

B.Tech 2026 | C++ & Python | DSA, System Design, ML | Quant Enthusiast

## Why this project?
I built this project to understand how memory allocation works under the hood — from OS-level allocation to reusable, fast, and thread-aware allocators.

## Project Overview
This repository contains multiple custom memory allocators written in C++, each improving on the previous one.

## Implementations
- Basic Allocator – Direct OS-level allocation
- Free List Allocator – Memory reuse using linked lists
- Size Class Allocator – Fast allocations using fixed-size bins
- Multi-threaded Allocator – Thread-local caches with central allocator

## Key Concepts
- Manual memory management
- Pointer arithmetic
- Free lists
- Size classes
- Thread-local storage
- Lock-based synchronization

## What I Learned
- How real-world memory allocators work
- Performance vs fragmentation trade-offs
- Designing scalable systems in C++

## Limitations
- Windows-only implementation
- Simplified large object handling

## Future Improvements
- Block coalescing
- Linux support
- Benchmarking
