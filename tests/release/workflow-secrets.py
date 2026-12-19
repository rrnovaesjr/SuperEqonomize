"""Check the App key wiring without reading any credentials."""
from pathlib import Path
import unittest

import yaml


def workflow(name):
    return yaml.safe_load(Path(f".github/workflows/{name}.yml").read_text())


class ReleaseSecrets(unittest.TestCase):
    def test_only_app_key_passes_to_release_workflows(self):
        for caller, job, target in [
            ("hotfix", "hotfix", "release"),
            ("release", "snapshot", "next-snapshot"),
        ]:
            with self.subTest(caller=caller, job=job):
                call = workflow(caller)["jobs"][job]
                self.assertEqual(call["uses"], f"./.github/workflows/{target}.yml")
                self.assertEqual(call.get("secrets"), {
                    "RELEASE_APP_PRIVATE_KEY": "${{ secrets.RELEASE_APP_PRIVATE_KEY }}"
                })
                doc = workflow(target)
                # PyYAML reads an unquoted 'on' as True under YAML 1.1.
                events = doc.get("on", doc.get(True))
                key = events["workflow_call"]["secrets"]["RELEASE_APP_PRIVATE_KEY"]
                self.assertFalse(key["required"])  # Environment-only keys also work.

    def test_app_key_stays_out_of_builds(self):
        for job in ("checks", "stable"):
            self.assertNotIn("secrets", workflow("release")["jobs"][job])

    def test_token_jobs_use_the_protected_environment(self):
        for name, jobs in [("release", ["verify-bot", "publish", "integrate"]),
                           ("next-snapshot", ["prepare"])]:
            for job in jobs:
                with self.subTest(job=job):
                    config = workflow(name)["jobs"][job]
                    self.assertEqual(config["environment"], "release-bot")
                    bot = next(s for s in config["steps"] if s.get("id") == "bot")
                    self.assertEqual(bot["with"]["private-key"],
                                     "${{ secrets.RELEASE_APP_PRIVATE_KEY }}")


if __name__ == "__main__":
    unittest.main()
