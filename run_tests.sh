#!/bin/bash
set -e

echo "=== Test 1: Compile with threads enabled ==="
g++ -std=c++17 -Wall -Wextra -Iinclude -pthread test_thread_storage_const.cpp -o test_ts_threads
echo "Compile OK"
./test_ts_threads

echo ""
echo "=== Test 2: Compile with CHAISCRIPT_NO_THREADS ==="
g++ -std=c++17 -Wall -Wextra -Iinclude -DCHAISCRIPT_NO_THREADS -DCHAISCRIPT_NO_THREADS_WARNING test_thread_storage_const.cpp -o test_ts_nothreads
echo "Compile OK"
./test_ts_nothreads

echo ""
echo "=== All tests passed ==="
