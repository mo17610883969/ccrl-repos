import subprocess
import sys

def run(label, cmd, run_after=None):
    print(f"=== {label} ===")
    print(f"Compile command: {' '.join(cmd)}")
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.stdout:
        print(f"STDOUT:\n{r.stdout}")
    if r.stderr:
        print(f"STDERR:\n{r.stderr}")
    print(f"Compile exit code: {r.returncode}")
    if run_after and r.returncode == 0:
        print(f"--- Run {run_after} ---")
        r2 = subprocess.run([run_after], capture_output=True, text=True)
        if r2.stdout:
            print(f"STDOUT:\n{r2.stdout}")
        if r2.stderr:
            print(f"STDERR:\n{r2.stderr}")
        print(f"Run exit code: {r2.returncode}")
    print()

run(
    "Mode 1: Threads Enabled",
    ["g++", "-std=c++17", "-Wall", "-Wextra", "-Iinclude", "-pthread",
     "test_thread_storage_const.cpp", "-o", "test_ts_threads"],
    "./test_ts_threads"
)

run(
    "Mode 2: Threads Disabled",
    ["g++", "-std=c++17", "-Wall", "-Wextra", "-Iinclude",
     "-DCHAISCRIPT_NO_THREADS", "-DCHAISCRIPT_NO_THREADS_WARNING",
     "test_thread_storage_const.cpp", "-o", "test_ts_nothreads"],
    "./test_ts_nothreads"
)
