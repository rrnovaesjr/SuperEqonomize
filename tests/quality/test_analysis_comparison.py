"""Exercise the advisory comparison against real Git revisions."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[2] / "scripts/compare-analysis.py"


class AnalysisComparison(unittest.TestCase):
    def compare(self, before, after):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            source = root / "src/example.cpp"

            def git(*args):
                subprocess.run(["git", *args], cwd=root, check=True, capture_output=True)

            def revision(label, lines, warnings):
                source.write_text(lines)
                git("add", "src")
                git("-c", "user.name=Test", "-c", "user.email=test@example.org",
                    "commit", "-m", label)
                with (root / label).open("w") as stream:
                    stream.write("tool\tseverity\tpath\tline\tcolumn\tmessage\n")
                    for line in warnings:
                        stream.write(f"cppcheck\twarning\tsrc/example.cpp\t{line}\t1\tDuplicate [id]\n")

            git("init")
            revision("before", *before)
            revision("after", *after)
            result = subprocess.run(
                [sys.executable, SCRIPT, "HEAD^", "before", "after"],
                cwd=root, check=True, capture_output=True, text=True,
            )
            with (root / "comparison.tsv").open() as stream:
                rows = csv.DictReader(stream, delimiter="\t")
                return result.stdout, [(r["status"], r["line"]) for r in rows]

    def test_equal_totals_can_hide_a_new_warning_and_a_resolution(self):
        summary, rows = self.compare(
            ("first();\nsecond();\n", [1, 2]),
            ("added();\nfirst();\nfixed();\n", [1, 2]),
        )
        self.assertIn("| cppcheck | 1 | 1 | 1 |", summary)
        self.assertCountEqual(rows, [("new", "1"), ("existing", "2"), ("resolved", "2")])

    def test_deletion_shifts_only_the_following_findings(self):
        _, rows = self.compare(
            ("first();\ndeleted();\nlast();\n", [1, 2, 3]),
            ("first();\nlast();\n", [1, 2]),
        )
        self.assertCountEqual(rows, [("existing", "1"), ("resolved", "2"), ("existing", "2")])

    def test_new_warning_on_unchanged_source_is_visible(self):
        summary, rows = self.compare(
            ("first();\n", []),
            ("first();\nadded();\n", [1]),
        )
        self.assertIn("src/example.cpp:1:1 cppcheck Duplicate [id]", summary)
        self.assertEqual(rows, [("new", "1")])


if __name__ == "__main__":
    unittest.main()
