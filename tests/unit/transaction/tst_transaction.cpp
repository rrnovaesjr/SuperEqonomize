#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "budget.h"

class TransactionTest : public QObject {
	Q_OBJECT

private slots:
	void expenseAndIncomeAffectTheCorrectAccounts();
	void transferPreservesAmountsInEachCurrency();
	void negativeTransferReversesAccountsAndAmounts();
	void splitTotalTracksEditsAndRemovals();
	void debtPaymentSeparatesPrincipalFromCosts();
	void budgetDestroysRegisteredSplitItems();
};

void TransactionTest::expenseAndIncomeAffectTheCorrectAccounts() {
	Budget budget;
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	AssetsAccount savings(&budget, ASSETS_TYPE_SAVINGS, "Savings");
	ExpensesAccount groceries(&budget, "Groceries");
	IncomesAccount wages(&budget, "Wages");
	const QDate date(2025, 2, 15);

	Expense expense(&budget, 12.50, date, &groceries, &checking);
	Income income(&budget, 75.00, date, &wages, &checking);

	QCOMPARE(expense.accountChange(&checking), -12.50);
	QCOMPARE(expense.accountChange(&groceries), 12.50);
	QCOMPARE(expense.accountChange(&savings), 0.00);
	QCOMPARE(income.accountChange(&checking), 75.00);
	QCOMPARE(income.accountChange(&wages), -75.00);
	QCOMPARE(income.accountChange(&savings), 0.00);
}

void TransactionTest::transferPreservesAmountsInEachCurrency() {
	Budget budget;
	const QDate date(2025, 2, 15);
	Currency euro(&budget, "EUR", QString(), QString(), 1.0, date);
	Currency dollar(&budget, "USD", QString(), QString(), 1.25, date);
	budget.setDefaultCurrency(&euro);
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	AssetsAccount savings(&budget, ASSETS_TYPE_SAVINGS, "Savings");
	checking.setCurrency(&euro);
	savings.setCurrency(&dollar);

	Transfer transfer(&budget, 80.00, 100.00, date, &checking, &savings);

	QCOMPARE(transfer.accountChange(&checking), -80.00);
	QCOMPARE(transfer.accountChange(&savings), 100.00);
	QCOMPARE(transfer.accountChange(&checking, false, true), -80.00);
	QCOMPARE(transfer.accountChange(&savings, false, true), 80.00);
}

void TransactionTest::negativeTransferReversesAccountsAndAmounts() {
	Budget budget;
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	AssetsAccount savings(&budget, ASSETS_TYPE_SAVINGS, "Savings");

	Transfer transfer(&budget, -80.00, -100.00, QDate(2025, 2, 15), &checking, &savings);

	QCOMPARE(transfer.from(), &savings);
	QCOMPARE(transfer.to(), &checking);
	QCOMPARE(transfer.accountChange(&savings), -100.00);
	QCOMPARE(transfer.accountChange(&checking), 80.00);
}

void TransactionTest::splitTotalTracksEditsAndRemovals() {
	Budget budget;
	const QDate date(2025, 2, 15);
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	ExpensesAccount groceries(&budget, "Groceries");
	ExpensesAccount travel(&budget, "Travel");
	MultiItemTransaction split(&budget, date, &checking);

	auto *first = new Expense(&budget, 12.50, date, &groceries, &checking);
	auto *second = new Expense(&budget, 7.50, date, &travel, &checking);
	split.addTransaction(first);
	split.addTransaction(second);
	QCOMPARE(split.value(), -20.00);

	first->setValue(15.00);
	QCOMPARE(split.value(), -22.50);
	QCOMPARE(split.accountChange(&groceries), 15.00);

	split.removeTransaction(second);
	QCOMPARE(split.count(), 1);
	QCOMPARE(split.value(), -15.00);
	QCOMPARE(split.accountChange(&travel), 0.00);
}

void TransactionTest::debtPaymentSeparatesPrincipalFromCosts() {
	Budget budget;
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	AssetsAccount loan(&budget, ASSETS_TYPE_LIABILITIES, "Loan");
	DebtPayment payment(&budget, QDate(2025, 2, 15), &loan, &checking);
	payment.setPayment(100.00);
	payment.setInterest(12.50, true);
	payment.setFee(2.50);

	const double total = payment.value();
	const double costs = payment.cost();
	const double principal = payment.reduction();
	const double changeInChecking = payment.accountChange(&checking);
	const double changeInLoan = payment.accountChange(&loan, false);
	payment.clear();

	QCOMPARE(total, 115.00);
	QCOMPARE(costs, 15.00);
	QCOMPARE(principal, 100.00);
	QCOMPARE(changeInChecking, -115.00);
	QCOMPARE(changeInLoan, 100.00);
}

void TransactionTest::budgetDestroysRegisteredSplitItems() {
	class TrackedExpense : public Expense {
	public:
		TrackedExpense(Budget *budget, const QDate &date, ExpensesAccount *category,
		               AssetsAccount *account, int &destroyed)
			: Expense(budget, 12.50, date, category, account), destroyedCount(destroyed) {}

		~TrackedExpense() override { ++destroyedCount; }

	private:
		int &destroyedCount;
	};

	int destroyed = 0;
	{
		Budget budget;
		const QDate date(2025, 2, 15);
		auto *checking = new AssetsAccount(&budget, ASSETS_TYPE_CURRENT, "Checking");
		auto *parent = new ExpensesAccount(&budget, "Household");
		auto *groceries = new ExpensesAccount(&budget, "Groceries");
		parent->addSubCategory(groceries);
		budget.addAccount(checking);
		budget.addAccount(parent);
		budget.addAccount(groceries);

		auto *split = new MultiItemTransaction(&budget, date, checking);
		split->addTransaction(new TrackedExpense(&budget, date, groceries, checking, destroyed));
		budget.addSplitTransaction(split);
		QCOMPARE(destroyed, 0);
	}
	QCOMPARE(destroyed, 1);
}

int main(int argc, char **argv) {
	QTemporaryDir profile;
	if (!profile.isValid()) {
		qCritical("Could not create a temporary transaction test profile.");
		return 1;
	}

	qputenv("XDG_DATA_HOME", QFile::encodeName(profile.filePath("data")));
	QCoreApplication app(argc, argv);
	QCoreApplication::setOrganizationName("SuperEqonomizeTests");
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile.filePath("config"));
	QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, profile.filePath("system-config"));

	TransactionTest test;
	return QTest::qExec(&test, argc, argv);
}

#include "tst_transaction.moc"
