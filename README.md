Order Matching Engine
A C++ simulation of a stock exchange's matching engine — executes buy/sell orders by price-time priority, with multi-threaded order submission and mutex-protected order books to prevent race conditions.

#Features:

-> Price-time priority matching — best price first, then earliest arrival time at the same price
-> Partial fills — large orders matched across multiple smaller orders
-> Multi-threaded order submission — simulates concurrent clients submitting orders simultaneously
-> Thread-safe order books — mutex-based locking prevents race conditions during concurrent reads/writes
-> O(1) order cancellation — hash map tracks order locations for instant lookup
-> Real-time order book printing — view current buy/sell book state at any point
