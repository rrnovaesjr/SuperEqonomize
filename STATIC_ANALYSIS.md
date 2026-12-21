# Static analysis baseline

The initial scan covers the Linux application at `ab2040785946557fa9034fdfe93d79164920e97e`.
Run the [local checks](CONTRIBUTING.md#static-analysis-on-linux) to reproduce it.
The analysis files were added in the working tree. Application sources were
unchanged. These results are advisory.

## Scope and method

- Ubuntu 22.04 x86-64, GCC 11.4, qmake 3.1, Qt 5.15.3 with Charts and embedded
  resources. LLVM 14 intercepted the clean build. All 27 application translation
  units under `src/` were captured. Test programs, the acceptance driver and
  generated moc and resource sources are outside this baseline.
- Clang-Tidy 14.0.0 runs the focused checks in [.clang-tidy](.clang-tidy).
  Clazy 1.11 (LLVM 13.0.1) runs level 0. Review level 1 separately before
  expanding the baseline. Clang diagnostics emitted by each tool are included.
- Cppcheck 2.7 runs its default checks plus warnings, performance and portability.
  Its Qt model replaces system include paths because directly parsing the
  distribution headers triggered an unsupported-platform preprocessing error.
  The script supplies Linux and Qt version macros. This model cannot reproduce
  every Qt header or compiler behavior.
- The report keeps diagnostics located under `src/`, including headers. It
  counts each tool, severity, path, line, column and message combination once.
  Notes, external headers and build warnings remain in raw logs. Counts across
  tools overlap and do not represent a count of confirmed defects.

## Advisory counts

| Analyzer | Files | Findings |
| --- | ---: | --- |
| Clang-Tidy | 27 | 406 warnings |
| Clazy level 0 | 27 | 204 warnings including compiler diagnostics |
| Cppcheck | 26 | 4 errors, 42 warnings, 95 performance and 32 style findings |

The original 27-file Cppcheck scan reported 177 findings and took about
12 minutes 19 seconds. The 26-file benchmark took 108 seconds cold and
0.34 seconds warm on two workers. All 173 retained diagnostics matched.
These are local measurements, excluding compilation.

Only Cppcheck temporarily omits [overtimechart.cpp](src/overtimechart.cpp).
The four omitted findings are a possible null dereference at line 1963
(`nullPointerRedundantCheck`, unconfirmed), a value parameter at line 981
and postfix operators at lines 2718 and 2739. Restore coverage after
investigating the runtime. Scheduled cold scans use the same exclusion.

## Review queue

1. **Projected shares.** In [Security::shares](src/security.cpp#L308), the flag
   read at line 320 is set only when a scheduled reinvestment contributes shares.
   Test a holding with past reinvestments and no qualifying scheduled entry,
   including the option to exclude scheduled shares.
2. **Current month filters.** The [accounts](src/eqonomize.cpp#L6059) and
   [securities](src/eqonomize.cpp#L6184) handlers compare the start date with
   the first budget day and discard the result. Test switching from an earlier
   period with a non-default budget start day.
3. **Investment projections.** Clang-Tidy reports integer division inside
   `pow` at [security.cpp](src/security.cpp#L552) lines 552, 588, 640 and 645.
   A ratio of 5 days to 20 becomes zero. Establish the intended behavior for
   fractional periods and coincident dates before changing the calculations.
4. **Other Cppcheck errors.** Review the uninitialized member copied into
   [monthly budget data](src/eqonomize.cpp#L11001), the order of deletion and
   removal in [EqonomizeList](src/eqonomizelist.h#L42), and whether a nonempty
   split can yield an [empty account list](src/transaction.cpp#L2371).
   Confirm reachability and ownership before proposing fixes.

## Triage policy

Track fixes separately with regression tests. For example, both Clang-Tidy
and Cppcheck flag the same constructor parameters at [account.cpp](src/account.cpp#L32).
Review them together. Check Qt implicit sharing and call sites before changing
signatures. Cppcheck describes a dereference at `removeRef`, but the visible
operation passes a pointer to `removeOne`. Investigate the lifetime issue
without assuming a dereference occurred. No individual findings are suppressed.
