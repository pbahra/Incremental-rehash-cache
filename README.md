# Incremental-rehash-cache
A C++ hash table cache supporting linear, quadratic, and double-hash probing, with lazy deletion and non-blocking incremental rehashing that migrates data in 25% chunks across operations to avoid full-table rehash latency spikes.

## Dynamic Hash Table Cache

A C++ hash table cache built from scratch, supporting three configurable collision-resolution strategies and a non-blocking, incremental rehashing scheme that avoids the latency spikes of a full-table rehash.

## Overview

Most simple hash table implementations rehash the entire table in one pass once the load factor gets too high  which causes a noticeable pause. This project avoids that by keeping two tables with current and old simultaneously and migrating data gradually, a technique similar to how production systems like Redis handle resizing.

## Features
- Runtime-selectable collision handling: linear probing, quadratic probing, and double hashing, chosen via function pointers and enums
- Incremental rehashing — migrates 25% of the old table on each subsequent insert/remove call until the transfer completes, instead of blocking on a full rehash
- Lazy deletion — removed entries are flagged rather than removed outright, preserving probe sequences
- Automatic rehash triggers based on load factor (>0.5) and deleted-slot ratio (>0.8)
- Table sizes kept prime via built-in primality checking to reduce clustering
- Manual memory management across both tables with no leaks

### File Structure
- cache.h — Class declarations (Cache, Person)
- cache.cpp — Full implementation
- driver.cpp — Sample usage with 49 randomly generated entries
- mytest.cpp — 15-case unit test suite

## Build & Run
- g++ -std=c++11 -o driver driver.cpp cache.cpp
- g++ -std=c++11 -o mytest mytest.cpp cache.cpp
- ./driver     # inserts sample data and demonstrates removal/lookup
- ./mytest     # 15-case unit test suite

## Example Usage
- Cache cache(101, hashCode, DOUBLEHASH);
- cache.insert(Person("python", 123456, true));

- Person p = cache.getPerson("python", 123456);
- cache.changeProbPolicy(QUADRATIC);  // takes effect on next rehash

## Core Design Details
- Incremental Rehashing: When triggered, the current table becomes the "old" table, a larger prime-sized table is allocated as the new "current" table, and live entries are migrated in 25% increments across subsequent calls until the old table is fully drained and freed.
- Collision Handling: Each probing strategy computes the next index differently — linear adds i, quadratic adds i², and double hashing uses a secondary hash offset and all unified behind a single getProbeIndex() function.
- Memory Management: Both the current and old tables are properly deallocated on destruction, including mid-rehash cleanup.
