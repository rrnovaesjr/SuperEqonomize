#include <QtTest>

#include "currency.h"

class CurrencyTest : public QObject {
	Q_OBJECT

private slots:
	void conversion_data();
	void conversion();
	void historicalRate_data();
	void historicalRate();
	void historicalConversionUsesRatesAtTheRequestedDate();
};

void CurrencyTest::conversion_data() {
	QTest::addColumn<double>("amount");
	QTest::addColumn<double>("expected");
	QTest::newRow("cross-rate") << 80.0 << 100.0;
	QTest::newRow("negative") << -80.0 << -100.0;
	QTest::newRow("zero") << 0.0 << 0.0;
}

void CurrencyTest::conversion() {
	QFETCH(double, amount);
	QFETCH(double, expected);

	const QDate date(2025, 1, 10);
	Currency source;
	source.setExchangeRate(1.25, date);
	Currency target;
	target.setExchangeRate(1.5625, date);

	QCOMPARE(source.convertTo(amount, &target), expected);
	QCOMPARE(target.convertFrom(amount, &source), expected);
	QCOMPARE(target.convertTo(expected, &source), amount);
	QCOMPARE(source.convertTo(amount, &source), amount);
	QCOMPARE(source.convertFrom(amount, &source, date), amount);
}

void CurrencyTest::historicalRate_data() {
	QTest::addColumn<QDate>("date");
	QTest::addColumn<double>("nearest");
	QTest::addColumn<double>("exact");
	QTest::newRow("no-date") << QDate() << 1.5 << -1.0;
	QTest::newRow("before-first") << QDate(2025, 1, 9) << 1.25 << -1.0;
	QTest::newRow("exact-match") << QDate(2025, 1, 10) << 1.25 << 1.25;
	QTest::newRow("nearer-earlier") << QDate(2025, 1, 11) << 1.25 << -1.0;
	QTest::newRow("tie-prefers-earlier") << QDate(2025, 1, 12) << 1.25 << -1.0;
	QTest::newRow("nearer-later") << QDate(2025, 1, 13) << 1.5 << -1.0;
	QTest::newRow("after-last") << QDate(2025, 1, 15) << 1.5 << -1.0;
}

void CurrencyTest::historicalRate() {
	QFETCH(QDate, date);
	QFETCH(double, nearest);
	QFETCH(double, exact);

	Currency currency;
	QCOMPARE(currency.exchangeRate(date), 1.0);
	QCOMPARE(currency.exchangeRate(date, true), -1.0);

	currency.setExchangeRate(1.25, QDate(2025, 1, 10));
	currency.setExchangeRate(1.5, QDate(2025, 1, 14));

	QCOMPARE(currency.exchangeRate(date), nearest);
	QCOMPARE(currency.exchangeRate(date, true), exact);
}

void CurrencyTest::historicalConversionUsesRatesAtTheRequestedDate() {
	const QDate date(2025, 1, 10);
	const QDate later(2025, 1, 14);
	Currency source;
	source.setExchangeRate(1.25, date);
	source.setExchangeRate(2.0, later);
	Currency target;
	target.setExchangeRate(1.5625, date);
	target.setExchangeRate(1.5, later);

	QCOMPARE(source.convertTo(80.0, &target, date.addDays(1)), 100.0);
	QCOMPARE(target.convertFrom(80.0, &source, date.addDays(1)), 100.0);
	QCOMPARE(source.convertTo(80.0, &target), 60.0);
}

QTEST_APPLESS_MAIN(CurrencyTest)

#include "tst_currency.moc"
