#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

# Avoid offscreen platform and font cache allocations in the widget suite.
export QT_QPA_PLATFORM=minimal

# qmake runs each test in its own build/unit-tests/<suite> directory.
# Keep going after failures so every suite produces a report.
make -k -j2 test TESTRUNNER='valgrind --tool=memcheck --leak-check=full --show-leak-kinds=definite,indirect,possible --errors-for-leak-kinds=definite,indirect --error-exitcode=99 --log-file=memcheck.log'
