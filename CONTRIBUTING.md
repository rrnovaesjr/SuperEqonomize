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
