#include "budget.h"
#include "testprofile.h"

class SecurityTest : public QObject {
	Q_OBJECT

private slots:
	void quotationByDate_data();
	void quotationByDate();
	void partialSaleChangesSharesCostAndProfit();
	void cashAndReinvestedDividendsHaveDifferentEffects();
	void scheduledPurchaseCanBeExcluded();
};

void SecurityTest::quotationByDate_data() {
	QTest::addColumn<QDate>("date");
	QTest::addColumn<QDate>("quotationDate");
	QTest::addColumn<double>("price");
	const QDate first(2025, 1, 10);
	const QDate second(2025, 1, 14);
	QTest::newRow("before-first") << first.addDays(-1) << first << 20.0;
	QTest::newRow("first-exact") << first << first << 20.0;
	QTest::newRow("between-uses-previous") << second.addDays(-1) << first << 20.0;
	QTest::newRow("second-exact") << second << second << 25.0;
	QTest::newRow("after-last") << second.addDays(1) << second << 25.0;
}

void SecurityTest::quotationByDate() {
	QFETCH(QDate, date);
	QFETCH(QDate, quotationDate);
	QFETCH(double, price);

	Security security;
	QDate actualDate = date;
	QCOMPARE(security.getQuotation(date, &actualDate), 0.0);
	QVERIFY(!actualDate.isValid());

	security.setQuotation(QDate(2025, 1, 10), 20.0);
	security.setQuotation(QDate(2025, 1, 14), 25.0);
	QCOMPARE(security.getQuotation(date, &actualDate), price);
	QCOMPARE(actualDate, quotationDate);
}

void SecurityTest::partialSaleChangesSharesCostAndProfit() {
	Budget budget;
	AssetsAccount account(&budget, ASSETS_TYPE_SECURITIES, "Brokerage");
	Security security(&budget, &account, SECURITY_TYPE_STOCK);
	const QDate bought(2025, 1, 10);
	const QDate sold(2025, 1, 14);
	security.setQuotation(bought, 20.0);
	security.setQuotation(sold, 25.0);
	budget.addTransaction(new SecurityBuy(&security, 200.0, 10.0, bought, &account));
	budget.addTransaction(new SecuritySell(&security, 100.0, 4.0, sold, &account));

	QCOMPARE(security.shares(bought, false, true), 10.0);
	QCOMPARE(security.cost(bought), 200.0);
	QCOMPARE(security.profit(bought), 0.0);
	QCOMPARE(security.shares(sold, false, true), 6.0);
	QCOMPARE(security.cost(sold), 100.0);
	QCOMPARE(security.value(sold), 150.0);
	QCOMPARE(security.profit(sold), 50.0);
}

void SecurityTest::cashAndReinvestedDividendsHaveDifferentEffects() {
	Budget budget;
	AssetsAccount account(&budget, ASSETS_TYPE_SECURITIES, "Brokerage");
	IncomesAccount dividends(&budget, "Dividends");
	Security security(&budget, &account, SECURITY_TYPE_STOCK, 10.0);
	const QDate start(2025, 1, 10);
	const QDate cashDate = start.addDays(1);
	const QDate reinvestDate = start.addDays(2);
	security.setQuotation(start, 20.0);
	auto *cash = new Income(&budget, 12.0, cashDate, &dividends, &account);
	cash->setSecurity(&security);
	budget.addTransaction(cash);
	budget.addTransaction(new ReinvestedDividend(&budget, 20.0, 1.0, reinvestDate, &security, &dividends));

	QCOMPARE(security.shares(cashDate, false, true), 10.0);
	QCOMPARE(security.profit(cashDate), 12.0);
	QCOMPARE(security.shares(reinvestDate, false, true), 11.0);
	QCOMPARE(security.value(reinvestDate), 220.0);
	QCOMPARE(security.profit(reinvestDate), 32.0);
}

void SecurityTest::scheduledPurchaseCanBeExcluded() {
	Budget budget;
	AssetsAccount account(&budget, ASSETS_TYPE_SECURITIES, "Brokerage");
	Security security(&budget, &account, SECURITY_TYPE_STOCK, 2.0);
	const QDate purchaseDate(2025, 1, 14);
	security.setQuotation(purchaseDate, 20.0);
	auto *buy = new SecurityBuy(&security, 60.0, 3.0, purchaseDate, &account);
	budget.addScheduledTransaction(new ScheduledTransaction(&budget, buy, nullptr));

	QCOMPARE(security.shares(purchaseDate.addDays(-1), false, false), 2.0);
	QCOMPARE(security.shares(purchaseDate, false, false), 5.0);
	QCOMPARE(security.shares(purchaseDate, false, true), 2.0);
	QCOMPARE(security.cost(purchaseDate, false), 100.0);
	QCOMPARE(security.cost(purchaseDate, true), 40.0);
}

int main(int argc, char **argv) {
	return runWithTemporaryProfile<SecurityTest>(argc, argv);
}

#include "tst_security.moc"
