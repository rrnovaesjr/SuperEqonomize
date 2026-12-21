#!/usr/bin/env bash
# Produce advisory diagnostics from the same clean Linux qmake build.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
export LC_ALL=C.UTF-8
jobs=${JOBS:-2}
stage=${1:-all}
case "$stage" in
    all|prepare) ;;
    clang-tidy|clazy-standalone|cppcheck|report) out=$(realpath "${2:?Missing analysis directory}") ;;
    *) echo "Unknown analysis stage: $stage" >&2; exit 1 ;;
esac

prepare() {
    local capture=${INTERCEPT_BUILD:-intercept-build}
    if ! command -v "$capture" >/dev/null && [[ -z ${INTERCEPT_BUILD:-} ]]; then
        capture=/usr/lib/llvm-14/bin/intercept-build
    fi
    command -v "$capture" >/dev/null || { echo "Set INTERCEPT_BUILD to intercept-build" >&2; exit 1; }

    mkdir -p build/static-analysis
    if [[ $stage == prepare ]]; then
        out="$root/build/static-analysis/ci"
        mkdir "$out"
    else
        out=$(mktemp -d "$root/build/static-analysis/run.XXXXXXXX")
    fi
    echo "Analysis directory: $out"
    git rev-parse HEAD > "$out/revision"
    git status --porcelain > "$out/worktree"
    qmake -v > "$out/versions"
    g++ --version >> "$out/versions"
    (
        lrelease SuperEqonomize.pro &&
        cd "$out" &&
        qmake "$root/SuperEqonomize.pro" COMPILE_RESOURCES=yes RCC_DIR=build PREFIX=/usr &&
        "$capture" make -j"$jobs"
    ) > "$out/build.log" 2>&1 || { tail -30 "$out/build.log" >&2; exit 1; }

    # Only hand-written application translation units should be entry points.
    python3 - "$out" <<'PY'
import json
import re
from pathlib import Path
import sys

out = Path(sys.argv[1])
sources = {p.resolve() for p in Path("src").glob("*.cpp")}
records = json.loads((out / "compile_commands.json").read_text())
selected = [r for r in records if Path(r["file"]).resolve() in sources]
captured = {Path(r["file"]).resolve() for r in selected}
if not sources or len(selected) != len(sources) or captured != sources:
    sys.exit("Expected exactly one compile command for each src/*.cpp")
(out / "compile_commands.json").write_text(json.dumps(selected, indent=2))
# Cppcheck models Qt through qt.cfg. Parsing the distro headers directly
# triggers Qt platform detection errors because compiler builtins are absent.
(out / "cppcheck").mkdir(exist_ok=True)
# Temporary Cppcheck runtime exception. Keep the LLVM database complete.
selected = [r for r in selected if Path(r["file"]).name != "overtimechart.cpp"]
selected.sort(key=lambda record: record["file"])
for record in selected:
    record["command"] = re.sub(r" -I/usr/\S+", "", record["command"])
(out / "cppcheck/compile_commands.json").write_text(json.dumps(selected, indent=2))
PY
    # Preserve the version guards used by the Linux build.
    local qt
    qt=$(qmake -query QT_VERSION)
    cat > "$out/cppcheck/qt-version.h" <<EOF
#define Q_OS_LINUX 1
#define Q_OS_UNIX 1
#define QT_VERSION_CHECK(a,b,c) (((a)<<16)|((b)<<8)|(c))
#define QT_VERSION QT_VERSION_CHECK(${qt//./,})
EOF
}

run_analyzer() {
    local tool=$1 workers=$2
    "$tool" --version > "$out/$tool.version" 2>&1
    echo "Running $tool"
    if [[ $tool == cppcheck ]]; then
        local cache="$root/build/cppcheck-cache"
        mkdir -p "$cache"
        cppcheck --project="$out/cppcheck/compile_commands.json" --library=qt \
            --cppcheck-build-dir="$cache" --include="$out/cppcheck/qt-version.h" \
            -j "$workers" --enable=warning,performance,portability \
            '--template={file}:{line}:{column}: {severity}: {message} [{id}]' > "$out/$tool.log" 2>&1
        return
    fi
    # Clang may select a newer GCC installation without libstdc++ headers.
    includes=$(g++ -E -x c++ -v /dev/null 2>&1 | awk '/^ .*\/c\+\+\// {print $1}' | paste -sd:)
    if [[ -n $includes ]]; then
        export CPLUS_INCLUDE_PATH="$includes${CPLUS_INCLUDE_PATH:+:$CPLUS_INCLUDE_PATH}"
    fi

    local flags=()
    if [[ $tool == clazy-standalone ]]; then flags=(-checks=level0); fi
    "$tool" -p "$out" "${flags[@]}" src/*.cpp > "$out/$tool.log" 2>&1
}

case "$stage" in
    prepare) prepare; exit ;;
    report) ;;
    all)
        prepare
        if (( jobs >= 3 )); then
            run_analyzer cppcheck "$((jobs - 1))" &
            pid=$!
        fi
        run_analyzer clang-tidy 1
        run_analyzer clazy-standalone 1
        if (( jobs >= 3 )); then wait "$pid"; else run_analyzer cppcheck "$jobs"; fi
        ;;
    *) run_analyzer "$stage" "$jobs"; exit ;;
esac
python3 scripts/analysis-report.py "$out" | tee "$out/summary"
