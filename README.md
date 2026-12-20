# SuperEqonomize

SuperEqonomize is a fork of [Eqonomize!](https://eqonomize.github.io/), originally created by Hanna Knutsson. See [LICENSE.md](LICENSE.md) for licensing and credits.
SuperEqonomize is a personal accounting software, with focus on efficiency and ease of use for small households. SuperEqonomize provides a complete solution, with bookkeeping by double entry and support for scheduled recurring transactions, security investments, and budgeting. It gives a clear overview of past and present transactions, and development of incomes and expenses, with descriptive tables and charts, as well as an approximation of future account values.

![Image of Eqonomize](https://github.com/Eqonomize/eqonomize.github.io/blob/master/images/accounts.png?raw=true)

## Requirements
* Qt 5 or Qt 6 (preferably with Qt Charts module)

## Installation
Downloads for the original Eqonomize! are available on the [upstream downloads page](https://eqonomize.github.io/downloads.html).

In a terminal window in the top source code directory run
* `qmake SuperEqonomize.pro`
* `lrelease SuperEqonomize.pro` *(not required if using a release source tarball, only if using the git version)*
* `make` *(or `nmake` for Microsoft Windows)*
* `make install` *(as root, e.g. `sudo make install`)*

After installation, launch the application with `supereqonomize`.

## Unit tests

On Linux, configure the project from the repository root, then run all unit tests:

```sh
qmake SuperEqonomize.pro COMPILE_RESOURCES=yes RCC_DIR=build
make test
```

The suite sources live in `tests/unit/`, and each suite builds in its own directory under `build/unit-tests/`.
Use `make test-<suite>` to run a single suite, for example `make test-currency`.
The tests do not require a graphical session, translations, or a build of the application.

### Memory checks on Linux

After running qmake, install Valgrind (`sudo apt install valgrind` on Ubuntu)
and run `scripts/memcheck.sh`. This runs every Qt unit suite under Memcheck.
Invalid memory accesses, other Memcheck errors and definitely or indirectly
lost allocations fail the build. Possible leaks are reported for review.
Find each report in `build/unit-tests/<suite>/memcheck.log` or download the
diagnostics artifact from GitHub Actions.

## Acceptance tests on Linux

Install Ruby, its development headers, a C build toolchain, Bundler, Xvfb, xauth,
xdotool, ImageMagick, and Qt Test for the same Qt version as the application. On Ubuntu with Qt 5:

```sh
sudo apt install build-essential ruby ruby-dev ruby-bundler xvfb xauth xdotool \
  imagemagick qtbase5-dev
```

Bundler needs the headers for the Ruby version it runs to build native gems such as BigDecimal and FFI.

Build the application from the repository root and run Cucumber on a virtual display:

```sh
qmake COMPILE_RESOURCES=yes RCC_DIR=build
lrelease ./*.pro
make -j2
mkdir -p build/acceptance-driver
(cd build/acceptance-driver && qmake ../../tests/acceptance/driver && make -j2)
cd tests/acceptance
export BUNDLE_PATH="$PWD/../../build/acceptance-gems"
bundle install
xvfb-run -a bundle exec cucumber --format progress \
  --format html --out ../../build/acceptance-report.html
```

The window smoke test uses X11 and xdotool to send Ctrl+Q. The other
scenarios load a test-only Qt plugin into the application process.
It sends keyboard and mouse events with Qt Test and reads the visible widgets
through Qt accessibility. Run these scenarios alone without Xvfb from
`tests/acceptance` with the same `BUNDLE_PATH` as above.

```sh
bundle exec cucumber --exclude window_driver.feature
```

Open `build/acceptance-report.html` to see the smoke test screenshot and any
failure screenshots and logs. Each scenario uses a temporary application
profile and a copy of its fixture. Set `SUPEREQONOMIZE_BIN` to an absolute
path to test a different build with the same Qt version.

### Writing Gherkin scenarios

Describe one behavior per scenario. Use Given for context, When for the action
under test, and Then for an observable result. Keep incidental selectors and
click sequences in the step definitions. Consult the examples when writing or
reviewing scenarios. [BDD 101: Writing Good Gherkin](https://automationpanda.com/2017/01/30/bdd-101-writing-good-gherkin/)

## Features
* Bookkeeping
  * Bookkeeping by double entry
  * Transactions: expenses, incomes, transfers, and security transactions
  * Transaction properties: description, value, quantity, date, payee/payer, from/to account/category, tags, associated files, and comments (plus specific properties for transactions related to securities and loans)
  * Split transactions
  * Refunds and repayments
  * Explicit support for loans/debts with interest and fee payments
  * Scheduled transactions, with support for a wide range of recurrency schemes, and confirmation of occurrences
  * Support for multiple currencies, with selectable currency for each account (included currencies are automatically updated)
  * Reconciliation
  * Parameters of the last entered transaction, with the same description (or category or payee/payer), is automatically filled in when a description (or category/payer/payee) is entered (with auto-completion)
  * Value input fields support arithmetics and currency conversion
* Budgeting
  * Monthly budget for incomes and expenses categories
  * Ability to exclude categories from the budget
  * Custom start day of budget month
  * Displays previous months performance
  * Predicts future account values based on the budget and scheduled transactions
* Securities
  * Stocks, bonds, and mutual funds
  * Supported transactions: buy and sell of shares, trade of shares between different securities, dividends, and reinvested dividends
  * Displays value, cost, profit and yearly rate, with present total or for a specific period
  * Estimates future value and profit based on previous quotation changes and dividends
* Statistics
  * The main account view displays total values of accounts and categories for at present or a specified date, and value change, as well as budget/remaining budget, for a period
  * Each transaction list displays basic descriptive statistics and supports filtering of transactions based on date, value, category/account, description, and payee/payer
  * Line charts, bar charts and tables for display of change of profits, incomes and expenses over time, for all categories, a specific category, or a specific description within a category
  * Pie charts, bar charts, and tables for comparison of expenses or incomes between different categories, descriptions or payees/payers
  * Charts and reports can display total value, daily average, monthly averge, yearly average, quantity, and/or average value per quantity
* Saving, import, and export
  * Data is saved in a human readable and editable xml file
  * Flexible QIF import and export
  * Displayed data can be saved to a html or csv file, for display online and editing in a spreadsheet
  * Can import transactions from a csv file, for example a spreadsheet file, with a customizable number of variable transaction parameters
  * Tables can be saved as html files and charts in a number of different image formats, including png and jpeg


## Linux x86-64 downloads

Releases and hotfixes include a Linux x86-64 executable and license files in a
tar archive, plus a SHA-256 checksum. The executable is built on Ubuntu 22.04
and uses the system Qt 5 libraries. On Ubuntu 22.04, install the runtime with
`sudo apt install libqt5charts5 libqt5printsupport5 libqt5svg5`.

Download both files into the same directory. Replace the example version
with the release you downloaded.

```sh
name=supereqonomize-0.1.0-linux-x86_64
sha256sum --check "$name.tar.gz.sha256" &&
  tar -xzf "$name.tar.gz" &&
  "./$name/supereqonomize"
```

## Optional local Ubuntu packages

The build reads `VERSION` as `X.Y.Z` or `X.Y.Z-SNAPSHOT`. qmake replaces
`%VERSION%` in the HTML templates under `doc/html/C/` and writes the pages to
`build/doc/html/C/` in the build directory. Both embedded and installed manuals
use these pages. Changing `VERSION` triggers regeneration on the next `make`.

Run `./supereqonomize --version` to check the compiled version. The XML format
version remains independent. SuperEqonomize does not check for software updates automatically.

On Ubuntu 22.04 amd64 with the build dependencies and `dpkg-dev` installed, run

```sh
lrelease SuperEqonomize.pro
qmake COMPILE_RESOURCES=yes RCC_DIR=build PREFIX=/usr
make -j2
packaging/build-deb.sh
(cd build/packages && sha256sum --check *.sha256)
```

The package uses `~snapshot` so Debian considers the stable release newer.
Debian packaging is local only. GitHub Actions retains Linux archives, checksums and test diagnostics for seven days.

## Commit messages

Follow the [commit format](CONTRIBUTING.md#commit-messages) for commits and
squash merges. Release notes group changes by type and link to each commit.

## Releases and hotfixes

Run **Release** from `master` to publish the version in `VERSION` without
`-SNAPSHOT`. Choose the increment for the next snapshot (minor by default).
The workflow builds and tests the selected commit, then repeats the build,
Qt Test and Cucumber with the stable version. It creates a separate release
commit, annotates its tag with `scripts/changelog.sh`, and publishes the
Linux x86-64 archive and SHA-256 file through a draft GitHub release. Only the next
snapshot is pushed to master.

For **Hotfix**, branch from the latest stable tag, leave `VERSION` unchanged,
and push the fix and regression tests. Dispatch from `master` and enter the
branch name. Both builds use the recorded branch commit, with the next patch
number applied for the second build. After publication the workflow merges
the tested source into master. It retains the development snapshot unless
that number was just released, in which case it advances one patch.
Conflicts or rejected master pushes trigger a review PR from a branch pinned
to the tested source. Keep master's development version when resolving it.

### Release bot setup

1. Register a private GitHub App under Developer settings. Use the repository
   URL as its homepage, disable webhooks and grant repository Contents read
   and write access. Install it only on SuperEqonomize.
2. In repository Settings → Environments, create `release-bot`. Allow deployments
   only from the `master` branch. Set the environment variable
   `RELEASE_APP_CLIENT_ID` to the app's client ID and the environment secret
   `RELEASE_APP_PRIVATE_KEY` to the entire generated PEM file. Keep the key
   out of Git and chat.
3. Add the installed app to the bypass list of the applicable master rulesets
   with **Always allow**. Check any separate branch protections. Keep unrelated
   protections such as force-push restrictions in separate rulesets without
   this bypass.
4. For tag rulesets matching `v*`, grant the app **Always allow** on rulesets
   restricting tag creation or requiring linear history. The first release
   includes inherited merge commits. Keep tag update and deletion restrictions
   in a separate ruleset without bypass.
5. Allow GitHub Actions to create pull requests for conflict recovery.
   Git uses the app token to push annotated tags. The built-in token handles
   GitHub release assets, publication and fallback pull requests.

The release checks app authentication before publication. Snapshot and hotfix
commits pushed directly to master include `[skip ci]`. Run **Build and test**
manually on master to check the merged result. A skipped push does not
satisfy required checks. The hotfix fallback PR uses the original source
commit without adding a skip instruction.

If publication succeeded and snapshot preparation failed, check the latest
published tag. To recover after a workflow fix, run **Prepare next snapshot**
directly on `master` with the original increment. This uses the latest stable
release and skips the commit if the version already matches. Do not publish
the same version again.

For a failed upload or follow-up job with unchanged workflow code, rerun failed
jobs in the same run to reuse the selected commits and artifacts. Run
`tests/release/dry-run.sh` locally to exercise publication and integration
with a temporary remote and simulated GitHub responses.
