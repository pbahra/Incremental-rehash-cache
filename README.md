# Incremental-rehash-cache
A C++ hash table cache supporting linear, quadratic, and double-hash probing, with lazy deletion and non-blocking incremental rehashing that migrates data in 25% chunks across operations to avoid full-table rehash latency spikes.
