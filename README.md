# C++ MemoryPool

A simple high-performance object pool implemented in C++.

## Features

- Template based object pool
- Free list memory management
- Placement new construction
- Explicit object destruction
- Exception safe creation
- Memory usage statistics
- Debug mode invalid pointer detection
- Thread safe allocation/deallocation


## Design

MemoryPool pre-allocates a large memory block and manages free blocks using a singly linked free list.

Allocation:

free_list -> node -> next


Deallocation:

object -> free_list


## Build

```bash
mkdir build
cd build
cmake ..
make
