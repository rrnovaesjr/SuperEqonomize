"""Check GitHub review planning without contacting GitHub."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts"))
import analysis_review as review


def finding(line=10, status="new"):
    return dict(tool="clang-tidy", severity="warning", path="src/main.cpp",
                line=str(line), column="4", message="Division [id]", status=status)


def thread(comment, author="github-actions", **changes):
    return dict(id="thread", path=comment["path"], line=comment["line"],
                comments=dict(totalCount=1, nodes=[dict(body=comment["body"],
                                                       author={"__typename": "Bot", "login": author})]),
                isResolved=False, viewerCanResolve=True, **changes)


class Review(unittest.TestCase):
    def test_only_new_changed_lines_receive_up_to_twenty_comments(self):
        rows = [finding(1, "existing"), finding(2, "resolved")] + [finding(i) for i in range(3, 26)]
        comments, _ = review.plan(rows, [], {"src/main.cpp": set(range(1, 25)) - {3}})
        self.assertEqual([c["line"] for c in comments], list(range(4, 24)))

    def test_shifted_thread_is_reused_and_only_bot_threads_are_resolved(self):
        changed = {"src/main.cpp": {10, 11}}
        comments, _ = review.plan([finding()], [], changed)
        previous = thread(comments[0])
        previous["line"] = 11
        self.assertEqual(review.plan([finding(11)], [previous], changed), ([], []))
        self.assertEqual(review.plan([], [previous], changed), ([], ["thread"]))
        self.assertEqual(review.plan([], [thread(comments[0], "human")], changed), ([], []))
        previous["comments"]["totalCount"] = 2
        self.assertEqual(review.plan([], [previous], changed), ([], []))

    def test_diff_positions_skip_removed_lines_and_context(self):
        patch = "@@ -8,2 +8,3 @@\n context\n-old\n+one\n+two\n@@ -30 +31 @@\n-a\n+b"
        self.assertEqual(review.additions(patch), {9, 10, 31})

    def test_second_run_updates_summary_without_repeating_review(self):
        writes = []
        previous = []

        def github(endpoint, method="GET", **body):
            if endpoint.endswith("/pulls/7"):
                return {"head": {"sha": "abc"}, "state": "open"}
            if "/comments?" in endpoint:
                return [{"user": {"login": "github-actions[bot]"}, "id": 8,
                         "body": review.SUMMARY}] if previous else []
            if "/files?" in endpoint:
                return [{"filename": "src/main.cpp", "patch": "@@ -9,0 +10 @@\n+test", "sha": "blob"}]
            if endpoint == "graphql":
                page = {"nodes": previous, "pageInfo": {"hasNextPage": False}}
                return {"data": {"repository": {"pullRequest": {"reviewThreads": page}}}}
            writes.append((method, endpoint))
            if endpoint.endswith("/reviews"):
                self.assertEqual(body["event"], "COMMENT")
                self.assertEqual(body["commit_id"], "abc")
                previous.append(thread(body["comments"][0]))

        with tempfile.TemporaryDirectory() as tmp, patch.object(review, "api", github), \
                patch.object(review.subprocess, "check_output", return_value="blob"):
            directory = Path(tmp)
            (directory / "comparison.md").write_text("Summary")
            (directory / "comparison.tsv").write_text(
                "\t".join(finding()) + "\n" + "\t".join(finding().values()) + "\n")
            for _ in range(2):
                review.publish(directory, "owner/repo", 7, "abc", "https://example.org")
        self.assertEqual(writes, [
            ("POST", "repos/owner/repo/issues/7/comments"),
            ("POST", "repos/owner/repo/pulls/7/reviews"),
            ("PATCH", "repos/owner/repo/issues/comments/8"),
        ])
