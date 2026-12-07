# Incremental Rehash Cache

A hash table cache written in C++ from scratch. It supports linear, quadratic, and double-hash probing, uses lazy deletion, and resizes through non-blocking incremental rehashing.

## Overview

Most simple hash tables rehash the entire table in one pass once the load factor gets too high. That causes a noticeable pause, and with a large table a single insert can suddenly become very slow.

This project avoids that pause. When a resize is triggered, it keeps two tables at the same time, the new current table and the old one, and moves entries over gradually: 25% of the old table on each later insert or remove call. No single operation ever pays the full cost of a resize. Production systems like Redis use a similar technique to resize their hash tables.

## Technologies

- **C++11**
- **g++** and **Make**
- **Valgrind**, for memory-leak checking
- Function pointers and enums to make the hash function and probing strategy configurable

## Features

- **Three collision-resolution strategies:** linear probing, quadratic probing, and double hashing, selectable at runtime and switchable with `changeProbPolicy()`
- **Incremental rehashing:** migrates 25% of the old table per operation instead of blocking on a full rehash
- **Lazy deletion:** removed entries are flagged rather than erased, so probe sequences stay intact
- **Automatic rehash triggers:** when the load factor goes above 0.5, or when the share of deleted slots goes above 0.8
- **Prime table sizes:** sizes are kept prime (101 to 99,991) to reduce clustering
- **Manual memory management:** both tables are freed correctly, even when the cache is destroyed in the middle of a rehash. Valgrind reports no leaks.

## Project Structure

| File | Description |
|------|-------------|
| `cache.h` | Class declarations (`Cache`, `Person`) |
| `cache.cpp` | Full implementation |
| `mytest.cpp` | Unit test suite (15 tests) |
| `driver.cpp` | Sample program that inserts 49 random entries and removes some |
| `Makefile` | Builds and runs the tests, with an optional Valgrind target |

## Build & Run

Requires `g++` with C++11 support (Linux, macOS, or WSL on Windows).

```bash
git clone https://github.com/pbahra/Incremental-rehash-cache.git
cd Incremental-rehash-cache

# Build and run the test suite
make
make run

# Build and run the sample driver
g++ -std=c++11 -o driver driver.cpp cache.cpp
./driver
```

## Example Usage

```cpp
#include "cache.h"

// hashCode is a user-supplied hash function (see driver.cpp)
Cache cache(101, hashCode, DOUBLEHASH);

cache.insert(Person("python", 123456, true));
Person p = cache.getPerson("python", 123456);

cache.updateID(p, 654321);
cache.remove(Person("python", 654321, true));

cache.changeProbPolicy(QUADRATIC);   // takes effect on the next rehash
```

Sample output from `./driver`, which dumps the table after inserting 49 entries and removing 2 (the second number in each entry is 1 for live and 0 for deleted):

```text
Inserting 49 data nodes!
Removing data node python (205595, 1)
Removing data node python (980680, 1)
Dump for the current table:
[0] :
[1] : python (574565, 1)
[2] :
[3] : prolog (981167, 1)
...
[62] : python (205595, 0)
...
[86] : python (980680, 0)
```

## Testing

`mytest.cpp` contains 15 unit tests. They cover:

- inserting, finding, and removing entries, both with and without collisions
- triggering a rehash through inserts (load factor) and through deletes (deleted ratio)
- checking that a rehash fully completes
- updating IDs and changing the probing policy
- rejecting invalid IDs and duplicates

```text
$ make && make run
Running Cache class tests...
================================
testInsertNonColliding: PASSED
testInsertColliding: PASSED
...
testInsertDuplicate: PASSED
================================
Tests passed: 15/15
```

To check for memory leaks:

```bash
make valgrind
# All heap blocks were freed -- no leaks are possible
```

## Design Details

- **Incremental rehashing:** When a rehash is triggered, the current table becomes the "old" table and a larger, prime-sized table becomes the new "current" table. Each later insert or remove moves another 25% of the old table's live entries until it's empty, and then the old table is freed.
- **Collision handling:** Each probing strategy computes the next index differently. Linear probing adds *i*, quadratic probing adds *i²*, and double hashing adds a multiple of a secondary hash. All three go through a single `getProbeIndex()` function.
- **Lookups during a rehash:** `getPerson()`, `remove()`, and `updateID()` check both tables, so data stays reachable while it's being moved.

## My Role

This was an individual project for CMSC 341 (Data Structures) at UMBC, published with the instructor's permission. The course provided the project specification and the sample driver (`driver.cpp`). I wrote the implementation in `cache.cpp` and the test suite in `mytest.cpp`.

## What I Learned

The trickiest part was keeping lookups and removals correct while data was split across two tables mid-rehash. It made me appreciate why lazy deletion matters: erasing an entry outright breaks the probe chain for every key that collided past it.
