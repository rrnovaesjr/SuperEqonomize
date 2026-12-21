"""Publish an advisory review from the completed PR comparison."""
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

SUMMARY = "<!-- supereqonomize-analysis -->"
MARK = "<!-- supereqonomize-finding:"
THREADS = """
query($owner:String!, $name:String!, $number:Int!, $cursor:String) {
  repository(owner:$owner, name:$name) {
    pullRequest(number:$number) {
      reviewThreads(first:50, after:$cursor) {
        pageInfo { hasNextPage endCursor }
        nodes { id path line isResolved viewerCanResolve
          comments(first:1) { totalCount nodes { author { __typename login } body } }
        }
      }
    }
  }
}"""
RESOLVE = """
mutation($id:ID!) {
  resolveReviewThread(input:{threadId:$id}) { thread { isResolved } }
}"""


def api(endpoint, method="GET", **body):
    args = ["gh", "api", endpoint, "--method", method]
    if body:
        args += ["--input", "-"]
    return json.loads(subprocess.check_output(
        args, input=json.dumps(body) if body else None, text=True))


def pages(endpoint):
    for page in range(1, 1000):
        batch = api(f"{endpoint}?per_page=100&page={page}")
        yield from batch
        if len(batch) < 100:
            return
    raise RuntimeError("Incomplete GitHub response")


def threads(repo, number):
    owner, name = repo.split("/")
    variables = dict(owner=owner, name=name, number=number)
    while True:
        response = api("graphql", "POST", query=THREADS, variables=variables)
        batch = response["data"]["repository"]["pullRequest"]["reviewThreads"]
        yield from batch["nodes"]
        if not batch["pageInfo"]["hasNextPage"]:
            return
        variables["cursor"] = batch["pageInfo"]["endCursor"]


def additions(patch):
    lines = set()
    line = None
    for text in patch.splitlines():
        hunk = re.match(r"^@@ -[0-9,]+ \+(\d+)", text)
        if hunk:
            line = int(hunk[1])
        elif line is not None and text.startswith((" ", "+")):
            if text.startswith("+"):
                lines.add(line)
            line += 1
    return lines


def marker(row):
    # GitHub tracks path and line as the PR changes.
    identity = [row[k] for k in ("tool", "severity", "column", "message")]
    digest = hashlib.sha256(json.dumps(identity).encode()).hexdigest()
    return f"{MARK}{digest} -->"


def plan(rows, previous, changed):
    active = {(r["path"], int(r["line"]), marker(r)) for r in rows if r["status"] != "resolved"}
    seen, resolve = set(), []
    for item in previous:
        comments = item["comments"]
        if not comments["nodes"]:
            continue
        root = comments["nodes"][0]
        author = root["author"] or {}
        if author.get("__typename") != "Bot" or author["login"] not in ("github-actions", "github-actions[bot]"):
            continue
        tag = root["body"].split("\n", 1)[0].strip()
        if not tag.startswith(MARK):
            continue
        key = item["path"], item["line"], tag
        seen.add(key)
        if (key not in active and not item["isResolved"] and item["viewerCanResolve"]
                and comments["totalCount"] == 1
                and not any(p == key[0] and t == tag for p, _, t in active)):
            resolve.append(item["id"])

    candidates = []
    for row in rows:
        path, line = row["path"], int(row["line"])
        if row["status"] != "new" or line not in changed.get(path, set()):
            continue
        tag = marker(row)
        if (path, line, tag) not in seen:
            body = f"{tag}\n**{row['tool']} · {row['severity']}**\n\n    {row['message']}"
            candidates.append(dict(path=path, line=line, side="RIGHT", body=body))
    return candidates[:20], resolve


def publish(directory, repo, number, head, run_url):
    root = f"repos/{repo}"
    pull = f"{root}/pulls/{number}"
    current = api(pull)
    if current["head"]["sha"] != head or current["state"] != "open":
        return

    with (directory / "comparison.tsv").open(newline="") as stream:
        rows = list(csv.DictReader(stream, delimiter="\t"))
    summary = (directory / "comparison.md").read_text()
    count = sum(r["status"] == "new" for r in rows)
    body = (f"{SUMMARY}\n## Static analysis · {count} new findings\n"
            f"[Full report and artifacts]({run_url}) · `{head[:7]}`\n\n" + summary[:60000])
    issue = f"{root}/issues"
    existing = next((c for c in pages(f"{issue}/{number}/comments")
                     if c["user"]["login"] == "github-actions[bot]"
                     and c["body"].startswith(SUMMARY)), None)
    if existing:
        api(f"{issue}/comments/{existing['id']}", "PATCH", body=body)
    else:
        api(f"{issue}/{number}/comments", "POST", body=body)

    changed = {}
    paths = {r["path"] for r in rows if r["status"] == "new"}
    if paths:
        for file in pages(f"{pull}/files"):
            path = file["filename"]
            if path not in paths or not file.get("patch"):
                continue
            # The merge build may include base edits absent from the PR head.
            blob = subprocess.check_output(["git", "rev-parse", f"HEAD:{path}"], text=True).strip()
            if blob == file["sha"]:
                changed[path] = additions(file["patch"])
    comments, resolved = plan(rows, threads(repo, number), changed)
    if comments:
        api(f"{pull}/reviews", "POST", event="COMMENT", commit_id=head, comments=comments)
    for thread in resolved:
        api("graphql", "POST", query=RESOLVE, variables={"id": thread})


if __name__ == "__main__":
    env = os.environ
    publish(Path(sys.argv[1]), env["GITHUB_REPOSITORY"], int(env["PR_NUMBER"]),
            env["PR_HEAD"], f"{env['GITHUB_SERVER_URL']}/{env['GITHUB_REPOSITORY']}/actions/runs/{env['GITHUB_RUN_ID']}")
