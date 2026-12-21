"""Verify the baseline counts with synthetic diagnostics from the three tools."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]


class AnalysisReport(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.directory = Path(tmp.name)
        for tool in ("clang-tidy", "clazy-standalone", "cppcheck"):
            (self.directory / f"{tool}.log").touch()

    def report(self):
        return subprocess.run(
            [sys.executable, ROOT / "scripts/analysis-report.py", self.directory],
            capture_output=True, text=True,
        )

    def test_application_locations_are_distinct_and_header_repeats_count_once(self):
        warning = f"{ROOT}/src/budget.h:12:3: warning: Example [check]\n"
        (self.directory / "clang-tidy.log").write_text(
            warning * 2 + "/usr/include/example.h:1:2: warning: External\n"
            + "build/moc_budget.cpp:1:1: warning: Generated\n"
        )
        (self.directory / "clazy-standalone.log").write_text(warning)
        (self.directory / "cppcheck.log").write_text("src/main.cpp:2:1: error: Example [id]\n")
        result = self.report()
        self.assertEqual(result.returncode, 0, result.stderr)
        with (self.directory / "findings.tsv").open() as stream:
            rows = list(csv.DictReader(stream, delimiter="\t"))
        self.assertEqual([(r["tool"], r["path"]) for r in rows], [
            ("clang-tidy", "src/budget.h"),
            ("clazy-standalone", "src/budget.h"),
            ("cppcheck", "src/main.cpp"),
        ])

    def test_failed_preprocessing_cannot_produce_a_clean_baseline(self):
        (self.directory / "cppcheck.log").write_text(
            "/usr/include/qt.h:10:0: error: Unsupported OS [preprocessorErrorDirective]\n"
        )
        self.assertNotEqual(self.report().returncode, 0)


if __name__ == "__main__":
    unittest.main()
