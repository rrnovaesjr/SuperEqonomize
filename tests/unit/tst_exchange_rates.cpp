#include "budget.h"
#include "testprofile.h"

class ExchangeRatesTest : public QObject {
	Q_OBJECT

private slots:
	void readsValidRatesAndPreservesHistoryForAnAccountCurrency();
	void invalidResponsesLeaveExistingRatesUnchanged_data();
	void invalidResponsesLeaveExistingRatesUnchanged();
};

void ExchangeRatesTest::readsValidRatesAndPreservesHistoryForAnAccountCurrency() {
	Budget budget;
	const QDate oldDate(2025, 1, 8);
	const QDate firstDate(2025, 1, 9);
	const QDate latestDate(2025, 1, 10);
	auto *dollar = new Currency(&budget, "USD", QString(), QString(), 1.10, oldDate);
	budget.addCurrency(dollar);
	auto *checking = new AssetsAccount(&budget, ASSETS_TYPE_CURRENT, "Checking");
	checking->setCurrency(dollar);
	budget.addAccount(checking);

	const QByteArray response = R"XML(
<Envelope xmlns="http://www.ecb.int/vocabulary/2002-08-01/eurofxref">
  <Sender><name>ECB</name></Sender>
  <Cube>
    <Cube time="2025-01-10">
      <Cube currency="USD" rate="1.25"/>
      <Cube currency="GBP" rate="0.80"/>
      <Cube currency="CAD"/>
      <Cube currency="JPY" rate="-1"/>
    </Cube>
    <Metadata><Cube currency="USD" rate="9"/></Metadata>
    <Cube time="2025-01-09"><Cube currency="USD" rate="1.20"/></Cube>
  </Cube>
</Envelope>
)XML";

	const QString error = budget.loadECBData(response);
	QVERIFY2(error.isEmpty(), qPrintable(error));
	QCOMPARE(budget.findCurrency("USD"), dollar);
	QCOMPARE(dollar->exchangeRateSource(), EXCHANGE_RATE_SOURCE_ECB);
	QCOMPARE(dollar->exchangeRate(oldDate, true), 1.10);
	QCOMPARE(dollar->exchangeRate(firstDate, true), 1.20);
	QCOMPARE(dollar->exchangeRate(latestDate, true), 1.25);
	QCOMPARE(dollar->lastExchangeRateDate(), latestDate);

	const Currency *pound = budget.findCurrency("GBP");
	QVERIFY(pound);
	QCOMPARE(pound->exchangeRate(latestDate, true), 0.80);
	QCOMPARE(pound->exchangeRateSource(), EXCHANGE_RATE_SOURCE_ECB);
	QVERIFY(!budget.findCurrency("CAD"));
	QVERIFY(!budget.findCurrency("JPY"));
}

void ExchangeRatesTest::invalidResponsesLeaveExistingRatesUnchanged_data() {
	QTest::addColumn<QByteArray>("response");
	QTest::newRow("empty") << QByteArray();
	QTest::newRow("malformed-xml") << QByteArray("<Envelope><Cube></Envelope>");
	QTest::newRow("missing-date")
		<< QByteArray("<Envelope><Cube><Cube><Cube currency='USD' rate='1.25'/></Cube></Cube></Envelope>");
	QTest::newRow("missing-currency")
		<< QByteArray("<Envelope><Cube><Cube time='2025-01-10'><Cube rate='1.25'/></Cube></Cube></Envelope>");
	QTest::newRow("missing-rate")
		<< QByteArray("<Envelope><Cube><Cube time='2025-01-10'><Cube currency='USD'/></Cube></Cube></Envelope>");
	QTest::newRow("nonnumeric-rate")
		<< QByteArray("<Envelope><Cube><Cube time='2025-01-10'><Cube currency='USD' rate='invalid'/></Cube></Cube></Envelope>");
}

void ExchangeRatesTest::invalidResponsesLeaveExistingRatesUnchanged() {
	QFETCH(QByteArray, response);
	Budget budget;
	const QDate initialDate(2025, 1, 8);
	auto *dollar = new Currency(&budget, "USD", QString(), QString(), 1.10, initialDate);
	dollar->setExchangeRateSource(EXCHANGE_RATE_SOURCE_ECB);
	budget.addCurrency(dollar);
	const auto currencyCount = budget.currencies.size();

	QVERIFY(!budget.loadECBData(response).isEmpty());
	QCOMPARE(budget.currencies.size(), currencyCount);
	QCOMPARE(budget.findCurrency("USD"), dollar);
	QCOMPARE(dollar->exchangeRateSource(), EXCHANGE_RATE_SOURCE_ECB);
	QCOMPARE(dollar->exchangeRate(initialDate, true), 1.10);
	QCOMPARE(dollar->lastExchangeRateDate(), initialDate);
}

int main(int argc, char **argv) {
	return runWithTemporaryProfile<ExchangeRatesTest>(argc, argv);
}

#include "tst_exchange_rates.moc"
