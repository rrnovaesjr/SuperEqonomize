# Contributing to SuperEqonomize

## Commit messages

Use `type(scope): Summary` for the first line of each commit, including squash
merges. The scope is optional. Write the summary in English, start with an
imperative verb and describe the change in terms a release reader can understand.
Use a blank line before an optional body explaining why the change was needed.

```text
feat(investments): Show dividends by account
fix: Restore the selected budget when reopening a document
docs(manual): Explain how to import expenses
feat(import)!: Require a currency column in CSV files
```

Use a lowercase type. To flag a breaking change, put `!` immediately before
the colon and explain the migration in the body. The generator reads only
the subject line, so include the impact in the summary.

| Type | Release section |
| --- | --- |
| Any recognized type with `!` | Breaking changes |
| `feat` | Features |
| `fix` | Bug fixes |
| `perf` | Performance |
| `docs` | Documentation |
| `build`, `chore`, `ci`, `refactor`, `style`, `test` | Maintenance |
| Unknown type or untyped subject | Other |

## Preview release notes

From the repository root, substitute the proposed tag and previous release tag
in this example. The command prints Markdown without creating a tag.

```sh
scripts/changelog.sh v0.2.0 HEAD v0.1.0
```

The previous tag must be available locally. Omit it only for the first release,
which starts at the recorded fork point. The generator skips merge commits
and changes confined to `VERSION`. It omits empty sections and lists commits
in Git log order within each section. The same Markdown goes into the annotated
tag and GitHub release.

## Preparing a pull request

Use the [engineering guide](AGENTS.md) to choose tests and review the risks
of your change. Fill out the [pull request template](.github/PULL_REQUEST_TEMPLATE.md)
with concrete results, including any checks you could not run.

### Formatting

Follow the surrounding style and use EditorConfig for indentation. For C++,
use clang-format 14 or newer with `--style=file` on changed lines. The root
configuration uses tabs with a width of four. The application preserves its
existing access label and control statement style. The acceptance driver
uses four spaces. Keep include order and avoid reformatting unrelated code.

To preview formatting for a single range without editing the file, run

```sh
clang-format --style=file --lines=10:15 tests/unit/tst_security.cpp | diff -u tests/unit/tst_security.cpp -
```

A diff shows the proposed edits. Formatting is advisory.

## Static analysis on Linux

With the Qt build dependencies installed, add the following tools on Ubuntu
22.04 and run the advisory checks from the repository root.

```sh
sudo apt install clang-tools-14 clang-tidy clazy cppcheck python3
scripts/static-analysis.sh
```

Set `JOBS` to change the number of make and Cppcheck workers (default 2).
Set `INTERCEPT_BUILD` to the path to LLVM's `intercept-build` if it is outside
`PATH` and the Ubuntu LLVM 14 directory. Each run creates a clean shadow build
in `build/static-analysis/run.*`. It also refreshes the ignored Qt translations.
Keep the printed directory for comparison or remove it when finished.

Cppcheck reuses results in `build/cppcheck-cache/` across clean builds.
Run one local scan at a time. Move the cache aside to force a cold scan,
especially after changing analyzer versions or flags. Only Cppcheck skips
`src/overtimechart.cpp` while its runtime is investigated. Both LLVM tools
still cover the file.

The Static analysis workflow captures the build once, runs the three tools
in parallel and publishes a combined report in the Actions run summary and
artifacts. Pull requests, pushes to master and manual runs can restore a
compatible Cppcheck cache. The Monday run starts cold with the same scope.
Findings are advisory. A failed build, analyzer or reporting step fails CI.

Read `summary` for counts and `findings.tsv` for individual reports. The run
directory also contains the revision, worktree status, versions, per-tool `*.version` files, compilation
database, build log and analyzer logs. A nonzero exit means the run was
incomplete. Findings alone do not fail the run. Run
`python3 -B -m unittest discover -s tests/quality` to test reporting and
Cppcheck cache invalidation.

See the [static analysis baseline](STATIC_ANALYSIS.md) for the initial results,
limitations and follow-up work. When comparing revisions, use the same tool
versions, Qt configuration and checks. Review the underlying code before
classifying a diagnostic or changing a financial calculation.

### Pull request comparisons

The Actions summary compares the proposed merge with the exact PR base SHA.
The report job reuses a matching baseline cached by the target branch or an
earlier run of the PR. A cache miss triggers an additional clean scan of the
base with the current analysis scripts and Clang-Tidy configuration. Allow
extra time for the first run. The comparison remains advisory.

Download `static-analysis-report` for `comparison.tsv`. Existing and new rows
use merge revision locations. Resolved rows use base locations. Matching
accounts for inserted and deleted lines before a finding and requires the
same tool, severity, path, column and message on an unchanged line. Edits to
the flagged line, moves and renames can appear as a resolution and a new
finding. Review the diff before concluding that a defect has been fixed.

To compare locally, check out the analyzed merge revision, ensure the base
commit is available and run the following command. The comparison TSV is
written beside the merge report.

```sh
python3 scripts/compare-analysis.py "$BASE_SHA" "$BASE_DIR/findings.tsv" "$MERGE_DIR/findings.tsv"
```

For same-repository PRs, a separate advisory job updates one summary comment
and submits up to 20 new inline comments per run on added lines. It skips
existing threads and resolves its own unanswered threads when the diagnostic
disappears and GitHub allows resolution. It leaves discussions with replies
open. Findings without a usable diff location, including files that differ
between the PR head and the tested merge, remain in the report.

Fork and Dependabot PRs receive the Actions report only. Posting failures
do not block analysis. The review job alone gets pull request write access.
