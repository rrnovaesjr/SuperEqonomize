"""Exercise the real incremental analyzer on an isolated translation unit."""
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]


@unittest.skipUnless(shutil.which("cppcheck"), "Cppcheck is required")
class CppcheckCache(unittest.TestCase):
    def test_header_edit_invalidates_cached_diagnostics(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "scripts").mkdir()
            script = root / "scripts/static-analysis.sh"
            shutil.copy(ROOT / "scripts" / script.name, script)
            source = root / "example.cpp"
            source.write_text('#include "value.h"\nint readValue() { return VALUE; }\n')
            header = root / "value.h"
            header.write_text("#define VALUE (1 / 0)\n")

            def analyze(name):
                out = root / name
                db = out / "cppcheck"
                db.mkdir(parents=True)
                (db / "qt-version.h").touch()
                (db / "compile_commands.json").write_text(json.dumps([{
                    "file": str(source), "directory": str(root),
                    "command": f"c++ -c {source}",
                }]))
                subprocess.run([script, "cppcheck", out], check=True)
                return (out / "cppcheck.log").read_text()

            self.assertIn("[zerodiv]", analyze("cold"))
            self.assertTrue(any((root / "build/cppcheck-cache").iterdir()))
            self.assertIn("[zerodiv]", analyze("warm"))
            header.write_text("#define VALUE 42\n")
            self.assertNotIn("[zerodiv]", analyze("changed"))
            header.write_text("#define VALUE (1 / 0)\n")
            self.assertIn("[zerodiv]", analyze("restored"))


if __name__ == "__main__":
    unittest.main()
