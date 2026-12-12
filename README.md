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

## Acceptance tests on Linux

Install Ruby, its development headers, a C build toolchain, Bundler, Xvfb, xauth, xdotool, and ImageMagick. On Ubuntu:

```sh
sudo apt install build-essential ruby ruby-dev ruby-bundler xvfb xauth xdotool imagemagick
```

Bundler needs the headers for the Ruby version it runs to build native gems such as BigDecimal and FFI.

Build the application from the repository root and run Cucumber on a virtual display:

```sh
qmake COMPILE_RESOURCES=yes RCC_DIR=build
lrelease ./*.pro
make -j2
cd tests/acceptance
export BUNDLE_PATH="$PWD/../../build/acceptance-gems"
bundle install
xvfb-run -a bundle exec cucumber --format progress \
  --format html --out ../../build/acceptance-report.html
```

The first scenario opens a temporary test document and sends Ctrl+Q with xdotool.
Open `build/acceptance-report.html` from the repository root to see the screenshot
captured before the shortcut. Failed scenarios also attach the virtual display
and application log when available.
Each scenario uses a temporary application profile and socket directory. Set
`SUPEREQONOMIZE_BIN` to an absolute path to test a different build.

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

