"""Compare diagnostics on unchanged lines of the base and PR merge revisions."""
from collections import Counter
import csv
from functools import lru_cache
from pathlib import Path
import re
import subprocess
import sys

FIELDS = ["tool", "severity", "path", "line", "column", "message"]
HUNK = re.compile(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", re.MULTILINE)


def read(path):
    with path.open(newline="") as stream:
        rows = csv.reader(stream, delimiter="\t")
        if next(rows, None) != FIELDS:
            sys.exit(f"Invalid analysis report: {path}")
        return {tuple(row) for row in rows}


@lru_cache(None)
def hunks(base, path):
    diff = subprocess.check_output([
        "git", "diff", "--no-color", "--no-renames", "--unified=0",
        base, "HEAD", "--", path,
    ]).decode(errors="replace")
    return [(int(start), int(old or 1), int(new or 1))
            for start, old, _, new in HUNK.findall(diff)]


def project(base, finding):
    tool, severity, path, line, column, message = finding
    number = int(line)
    offset = 0
    for start, old, new in hunks(base, path):
        # A zero-length hunk inserts lines after the indicated base line.
        if number < start or (old == 0 and number == start):
            break
        if number < start + old:
            return None
        offset += new - old
    return tool, severity, path, str(number + offset), column, message


def main(base, before, after):
    remaining = read(after)
    counts = Counter()
    with (after.parent / "comparison.tsv").open("w", newline="") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(["status", *FIELDS])

        def record(status, finding):
            counts[finding[0], status] += 1
            writer.writerow([status, *finding])

        for original in sorted(read(before)):
            current = project(base, original)
            if current in remaining:
                remaining.remove(current)
                record("existing", current)
            else:
                record("resolved", original)
        for finding in sorted(remaining):
            record("new", finding)

    print(f"### Advisory comparison with `{base}`\n")
    print("| Analyzer | Existing | New | Resolved |")
    print("| --- | ---: | ---: | ---: |")
    for tool in ("clang-tidy", "clazy-standalone", "cppcheck"):
        print(f"| {tool} | {counts[tool, 'existing']} | {counts[tool, 'new']} | {counts[tool, 'resolved']} |")
    print("\nSee `comparison.tsv` in the report artifact for details.")
    if remaining:
        print("\nFirst 20 new findings\n")
        for tool, _, path, line, column, message in sorted(remaining)[:20]:
            print(f"    {path}:{line}:{column} {tool} {message}")


if __name__ == "__main__":
    main(sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3]))
