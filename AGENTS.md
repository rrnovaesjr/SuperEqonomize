# SuperEqonomize engineering guide

Run commands from the repository root. Read [CONTRIBUTING.md](CONTRIBUTING.md)
for commit and squash subjects. Use English for code, tests and documentation.
Keep user-facing strings in the Qt translation workflow. Preserve original
copyright and attribution notices verbatim.

## Making changes

- For a bug, reproduce it with a failing regression test. For a new business
  rule, write an example with the expected result first. Confirm the failure,
  implement the change and refactor with passing tests.
- Before restructuring legacy logic, characterize its current behavior. Keep
  calculations and validation in the model so every interface uses the same
  rules. Keep unrelated cleanup out of the patch.
- Use Qt Test for model behavior and Cucumber for user-visible workflows.
  Describe one behavior per scenario. Use Given for context, When for the
  action and Then for an observable result. Keep selectors in step definitions.
- Use temporary profiles and fixture copies. For manual data tests, work on
  a copy of `budget.eqz`. Keep personal financial data out of fixtures, logs
  and screenshots.

## Review guidelines

Prioritize data loss, incorrect balances and compatibility regressions.
For each finding, identify the affected code, a triggering input or sequence,
the expected result and the observed or likely impact. Distinguish confirmed
defects from questions. Review the following areas when touched.

- **Money and transfers.** Trace signs, currency precision, exchange rate
  direction and rounding through entry, storage and display. Check both
  accounts after editing or deleting a transfer. For example, a fee-free
  transfer of 10.00 between same-currency accounts must preserve their sum.
  Check that split amounts reconcile with the total.
- **Investments.** Check share counts, cost basis, fees and realized gains
  after partial sales. Use the correct quote for the valuation date. Verify
  that cash and reinvested dividends affect holdings and balances exactly once.
- **Persistence.** Consult [eqz_file_format](eqz_file_format). Exercise an
  older document through open, edit, save and reopen. Check references,
  precision and balances. A failed save must leave the original recoverable.
  Keep XML compatibility independent of the application version. Preserve
  existing settings identifiers when changing display names.
- **Qt.** Consider both Qt 5 and Qt 6, with Qt Charts optional. Check QObject
  ownership, signal lifetimes and duplicate connections. Exercise changed
  screens with representative data and relevant locales.
- **Releases.** Derive displayed and packaged versions from `VERSION`. Check
  stable and snapshot behavior. Keep generated manual pages in the build
  directory. Verify that tags and release assets correspond to the tested
  revision. Keep credentials out of untrusted jobs and logs.

## Verification

Choose checks that exercise the change. Report commands, outcomes and any
untested platforms or blocked checks in the pull request.

- Configure with `qmake SuperEqonomize.pro COMPILE_RESOURCES=yes RCC_DIR=build`.
  Run a focused suite such as `make test-security`, then `make test` for the
  full unit suite. See [unit tests and Memcheck](README.md#unit-tests).
- For application changes, run `lrelease SuperEqonomize.pro` and `make -j2`.
  Smoke-test startup with `QT_QPA_PLATFORM=offscreen ./supereqonomize --help`.
  Build the driver and run [Cucumber](README.md#acceptance-tests-on-linux)
  serially for affected workflows. Verify UI or investment changes in the app.
- For release automation, run `tests/release/dry-run.sh` and
  `python3 tests/release/workflow-secrets.py`. Use the dry run for publication
  tests. Publishing releases and pushing tags require explicit authorization.
