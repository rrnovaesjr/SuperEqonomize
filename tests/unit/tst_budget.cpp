#include <QXmlStreamReader>
#include "budget.h"
#include "testprofile.h"

class BudgetTest : public QObject {
	Q_OBJECT

private slots:
	void savedBudgetKeepsXmlCompatibilityVersion();
	void budgetMonthBoundaries_data();
	void budgetMonthBoundaries();
	void fiscalYearStartsAtConfiguredMonthAndDay();
	void categoryBudgetUsesMostRecentAmount_data();
	void categoryBudgetUsesMostRecentAmount();
};

void BudgetTest::savedBudgetKeepsXmlCompatibilityVersion() {
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	Budget budget;
	QFile file(directory.filePath("budget.eqz"));
	const QString error = budget.saveFile(file.fileName());
	QVERIFY2(error.isEmpty(), qPrintable(error));
	QVERIFY(file.open(QIODevice::ReadOnly));
	QXmlStreamReader xml(&file);
	QVERIFY(xml.readNextStartElement());
	QCOMPARE(xml.name().toString(), QString("EqonomizeDoc"));
	QCOMPARE(xml.attributes().value("version").toString(), QString("1.5.14"));
}

void BudgetTest::budgetMonthBoundaries_data() {
	QTest::addColumn<int>("startDay");
	QTest::addColumn<QDate>("date");
	QTest::addColumn<QDate>("first");
	QTest::addColumn<QDate>("last");
	QTest::addColumn<int>("month");
	QTest::addColumn<int>("year");

	QTest::newRow("day-before-custom-start")
		<< 10 << QDate(2025, 3, 9) << QDate(2025, 2, 10) << QDate(2025, 3, 9) << 2 << 2025;
	QTest::newRow("first-day-of-custom-period")
		<< 10 << QDate(2025, 3, 10) << QDate(2025, 3, 10) << QDate(2025, 4, 9) << 3 << 2025;
	QTest::newRow("before-january-period")
		<< 10 << QDate(2025, 1, 9) << QDate(2024, 12, 10) << QDate(2025, 1, 9) << 12 << 2024;
	QTest::newRow("first-day-of-january-period")
		<< 10 << QDate(2025, 1, 10) << QDate(2025, 1, 10) << QDate(2025, 2, 9) << 1 << 2025;
	QTest::newRow("before-february-month-end")
		<< 0 << QDate(2025, 2, 27) << QDate(2025, 1, 31) << QDate(2025, 2, 27) << 2 << 2025;
	QTest::newRow("february-month-end")
		<< 0 << QDate(2025, 2, 28) << QDate(2025, 2, 28) << QDate(2025, 3, 30) << 3 << 2025;
	QTest::newRow("leap-february-month-end")
		<< 0 << QDate(2024, 2, 29) << QDate(2024, 2, 29) << QDate(2024, 3, 30) << 3 << 2024;
	QTest::newRow("december-month-end-starts-next-year")
		<< 0 << QDate(2024, 12, 31) << QDate(2024, 12, 31) << QDate(2025, 1, 30) << 1 << 2025;
}

void BudgetTest::budgetMonthBoundaries() {
	QFETCH(int, startDay);
	QFETCH(QDate, date);
	QFETCH(QDate, first);
	QFETCH(QDate, last);
	QFETCH(int, month);
	QFETCH(int, year);

	Budget budget;
	budget.setBudgetDay(startDay);
	QCOMPARE(budget.firstBudgetDay(date), first);
	QCOMPARE(budget.lastBudgetDay(date), last);
	QCOMPARE(budget.daysInBudgetMonth(date), int(first.daysTo(last) + 1));
	QCOMPARE(budget.budgetMonth(date), month);
	QCOMPARE(budget.budgetYear(date), year);
}

void BudgetTest::fiscalYearStartsAtConfiguredMonthAndDay() {
	Budget budget;
	budget.setBudgetMonth(4);
	budget.setBudgetDay(10);

	const QDate lastOfPreviousYear(2025, 4, 9);
	const QDate firstOfNewYear(2025, 4, 10);
	QCOMPARE(budget.budgetYear(lastOfPreviousYear), 2024);
	QCOMPARE(budget.lastBudgetDayOfYear(lastOfPreviousYear), lastOfPreviousYear);
	QCOMPARE(budget.budgetYear(firstOfNewYear), 2025);
	QCOMPARE(budget.firstBudgetDayOfYear(firstOfNewYear), firstOfNewYear);
}

void BudgetTest::categoryBudgetUsesMostRecentAmount_data() {
	QTest::addColumn<int>("month");
	QTest::addColumn<double>("withFallback");
	QTest::addColumn<double>("exactOnly");
	QTest::newRow("before-first-budget") << 1 << -1.0 << -1.0;
	QTest::newRow("explicit-budget") << 2 << 120.0 << 120.0;
	QTest::newRow("use-previous-budget") << 3 << 120.0 << -1.0;
	QTest::newRow("explicit-zero") << 4 << 0.0 << 0.0;
	QTest::newRow("zero-carries-forward") << 5 << 0.0 << -1.0;
	QTest::newRow("new-budget-overrides-zero") << 6 << 150.0 << 150.0;
}

void BudgetTest::categoryBudgetUsesMostRecentAmount() {
	QFETCH(int, month);
	QFETCH(double, withFallback);
	QFETCH(double, exactOnly);

	ExpensesAccount category;
	QCOMPARE(category.monthlyBudget(2025, month), -1.0);
	category.setMonthlyBudget(2025, 2, 120.0);
	category.setMonthlyBudget(2025, 4, 0.0);
	category.setMonthlyBudget(2025, 6, 150.0);

	QCOMPARE(category.monthlyBudget(2025, month), withFallback);
	QCOMPARE(category.monthlyBudget(2025, month, true), exactOnly);
}

int main(int argc, char **argv) {
	return runWithTemporaryProfile<BudgetTest>(argc, argv);
}

#include "tst_budget.moc"
