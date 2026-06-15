#!/usr/bin/env bash
set -uo pipefail
cd /home/admin/cc_pro/L1/workspace/zy11436/runs/cc/repo

# Remove the throwaway preprocessor-repro scratch dir.
rm -rf .vaopt_repro

echo "==================== CONFIGURE ===================="
if ! cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug 2>&1 | tail -n 30; then
  echo "(Ninja configure failed; retrying with default generator)"
  rm -rf build
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug 2>&1 | tail -n 30
fi
if [ ! -f build/CMakeCache.txt ]; then
  echo "CONFIGURE_FAILED"
  exit 1
fi

echo "==================== COMPILER ===================="
grep -iE "CMAKE_CXX_COMPILER(_VERSION)?:" build/CMakeCache.txt || true

echo "==================== BUILD LOG TEST TARGETS ===================="
cmake --build build --target \
  log_log_test log_env_test log_module_id_test \
  log_fmt_fmt_logger_test log_fmt_level_test \
  log_binary_encoder_test 2>&1 | tail -n 80
echo "BUILD_EXIT=${PIPESTATUS[0]}"

echo "==================== RUN LOG TESTS ===================="
ctest --test-dir build -R '^log' --output-on-failure 2>&1 | tail -n 50
echo "CTEST_EXIT=${PIPESTATUS[0]}"
echo "==================== DONE ===================="
