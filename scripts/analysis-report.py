"""Summarize application diagnostics, counting repeated header reports once."""
from collections import Counter
import csv
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ("clang-tidy", "clazy-standalone", "cppcheck")
DIAGNOSTIC = re.compile(
    r"(.+?):(\d+):(\d+): (fatal error|error|warning|style|performance|portability|information): (.*)"
)


def findings(directory):
    for tool in TOOLS:
        log = directory / f"{tool}.log"
        for line in log.read_text(errors="replace").splitlines():
            if line.endswith(("[preprocessorErrorDirective]", "[syntaxError]", "[internalError]")):
                sys.exit(f"Incomplete analysis in {log}: {line}")
            match = DIAGNOSTIC.fullmatch(line)
            if not match:
                continue
            path, row, column, severity, message = match.groups()
            # LLVM tools can report paths relative to the compilation directory.
            source = Path(path)
            if not source.is_absolute():
                source = (ROOT if path.startswith("src/") else directory) / source
            source = source.resolve()
            if not source.is_relative_to(ROOT / "src"):
                continue
            yield tool, severity, str(source.relative_to(ROOT)), int(row), int(column), message


def main(directory):
    results = sorted(set(findings(directory)))
    with (directory / "findings.tsv").open("w", newline="") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(["tool", "severity", "path", "line", "column", "message"])
        writer.writerows(results)
    for tool in TOOLS:
        counts = Counter(item[1] for item in results if item[0] == tool)
        print(tool, sum(counts.values()), dict(counts))


if __name__ == "__main__":
    main(Path(sys.argv[1]))
