#include <memory>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include "budget.h"
#include "recurrence.h"
#include "testprofile.h"

class XmlTest : public QObject {
	Q_OBJECT

private slots:
	void recurrenceRoundTrip_data();
	void recurrenceRoundTrip();
	void recurrenceAcceptsMissingOptionalFields();
	void invalidRecurrenceDateIsRejected();
	void expenseRoundTrip();
	void legacyTransferValueIsRead();
	void invalidTransaction_data();
	void invalidTransaction();
};

static std::unique_ptr<Recurrence> readRecurrence(int type, QXmlStreamReader &reader, bool &valid) {
	switch (type) {
	case RECURRENCE_TYPE_DAILY: return std::make_unique<DailyRecurrence>(nullptr, &reader, &valid);
	case RECURRENCE_TYPE_WEEKLY: return std::make_unique<WeeklyRecurrence>(nullptr, &reader, &valid);
	case RECURRENCE_TYPE_MONTHLY: return std::make_unique<MonthlyRecurrence>(nullptr, &reader, &valid);
	case RECURRENCE_TYPE_YEARLY: return std::make_unique<YearlyRecurrence>(nullptr, &reader, &valid);
	}
	return nullptr;
}

void XmlTest::recurrenceRoundTrip_data() {
	QTest::addColumn<int>("type");
	QTest::addColumn<QByteArray>("fragment");
	QTest::addColumn<QDate>("first");
	QTest::addColumn<QDate>("next");
	QTest::addColumn<QDate>("last");
	QTest::addColumn<QVector<QDate>>("exceptions");

	QTest::newRow("daily")
		<< int(RECURRENCE_TYPE_DAILY)
		<< QByteArray("<recurrence startdate='2025-01-01' enddate='2025-01-09' frequency='2'>"
		              "<exception date='2025-01-03'/></recurrence>")
		<< QDate(2025, 1, 1) << QDate(2025, 1, 5) << QDate(2025, 1, 9)
		<< QVector<QDate>{QDate(2025, 1, 3)};
	QTest::newRow("weekly")
		<< int(RECURRENCE_TYPE_WEEKLY)
		<< QByteArray("<recurrence startdate='2025-01-07' frequency='2' days='25'/>")
		<< QDate(2025, 1, 7) << QDate(2025, 1, 10) << QDate() << QVector<QDate>();
	QTest::newRow("monthly")
		<< int(RECURRENCE_TYPE_MONTHLY)
		<< QByteArray("<recurrence startdate='2025-01-15' frequency='2' day='15'/>")
		<< QDate(2025, 1, 15) << QDate(2025, 3, 15) << QDate() << QVector<QDate>();
	QTest::newRow("yearly")
		<< int(RECURRENCE_TYPE_YEARLY)
		<< QByteArray("<recurrence startdate='2024-07-14' frequency='2' month='7' dayofmonth='14'/>")
		<< QDate(2024, 7, 14) << QDate(2026, 7, 14) << QDate() << QVector<QDate>();
}

void XmlTest::recurrenceRoundTrip() {
	QFETCH(int, type);
	QFETCH(QByteArray, fragment);
	QFETCH(QDate, first);
	QFETCH(QDate, next);
	QFETCH(QDate, last);
	QFETCH(QVector<QDate>, exceptions);

	QXmlStreamReader reader(fragment);
	QVERIFY(reader.readNextStartElement());
	bool valid = true;
	const auto recurrence = readRecurrence(type, reader, valid);
	QVERIFY(recurrence);
	QVERIFY(valid && !reader.hasError());
	QCOMPARE(recurrence->firstOccurrence(), first);
	QCOMPARE(recurrence->nextOccurrence(first), next);
	QCOMPARE(recurrence->lastOccurrence(), last);
	QCOMPARE(recurrence->exceptions, exceptions);

	QByteArray saved;
	QXmlStreamWriter writer(&saved);
	writer.writeStartElement("recurrence");
	recurrence->save(&writer);
	writer.writeEndElement();

	QXmlStreamReader rereader(saved);
	QVERIFY(rereader.readNextStartElement());
	valid = true;
	const auto restored = readRecurrence(type, rereader, valid);
	QVERIFY(restored);
	QVERIFY(valid && !rereader.hasError());
	QCOMPARE(restored->firstOccurrence(), first);
	QCOMPARE(restored->nextOccurrence(first), next);
	QCOMPARE(restored->lastOccurrence(), last);
	QCOMPARE(restored->exceptions, exceptions);
}

void XmlTest::recurrenceAcceptsMissingOptionalFields() {
	QXmlStreamReader reader(QByteArray("<recurrence startdate='2025-01-01'/>"));
	QVERIFY(reader.readNextStartElement());

	bool valid = true;
	DailyRecurrence recurrence(nullptr, &reader, &valid);
	QVERIFY(valid && !reader.hasError());
	QCOMPARE(recurrence.frequency(), 1);
	QCOMPARE(recurrence.fixedOccurrenceCount(), -1);
	QVERIFY(!recurrence.endDate().isValid());
	QVERIFY(recurrence.exceptions.isEmpty());
}

void XmlTest::invalidRecurrenceDateIsRejected() {
	QXmlStreamReader reader(QByteArray("<recurrence startdate='2025-02-29'/>"));
	QVERIFY(reader.readNextStartElement());

	bool valid = true;
	DailyRecurrence recurrence(nullptr, &reader, &valid);
	QVERIFY(!valid);
	QVERIFY(!recurrence.startDate().isValid());
}

void XmlTest::expenseRoundTrip() {
	Budget budget;
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	ExpensesAccount groceries(&budget, "Groceries");
	budget.assetsAccounts_id.insert(checking.id(), &checking);
	budget.expensesAccounts_id.insert(groceries.id(), &groceries);

	const QDate date(2025, 1, 15);
	Expense expense(&budget, 12.50, date, &groceries, &checking, "Market", "Lunch", 42);
	expense.setPayee("Store");
	expense.setQuantity(2);
	expense.addTag("food");

	QByteArray saved;
	QXmlStreamWriter writer(&saved);
	writer.writeStartElement("expense");
	expense.save(&writer);
	writer.writeEndElement();

	QXmlStreamReader reader(saved);
	QVERIFY(reader.readNextStartElement());
	bool valid = true;
	Expense restored(&budget, &reader, &valid);
	QVERIFY(valid && !reader.hasError());
	QCOMPARE(restored.id(), qlonglong(42));
	QCOMPARE(restored.date(), date);
	QCOMPARE(restored.from(), &checking);
	QCOMPARE(restored.category(), &groceries);
	QCOMPARE(restored.cost(), 12.50);
	QCOMPARE(restored.quantity(), 2.0);
	QCOMPARE(restored.description(), QString("Market"));
	QCOMPARE(restored.comment(), QString("Lunch"));
	QCOMPARE(restored.payee(), QString("Store"));
	QCOMPARE(restored.getTag(0), QString("food"));
}

void XmlTest::legacyTransferValueIsRead() {
	Budget budget;
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	AssetsAccount savings(&budget, ASSETS_TYPE_SAVINGS, "Savings");
	budget.assetsAccounts_id.insert(10, &checking);
	budget.assetsAccounts_id.insert(20, &savings);
	QXmlStreamReader reader(QByteArray("<transfer date='2025-01-15' from='10' to='20' value='18.5'/>"));
	QVERIFY(reader.readNextStartElement());

	bool valid = true;
	Transfer transfer(&budget, &reader, &valid);
	QVERIFY(valid && !reader.hasError());
	QCOMPARE(transfer.from(), &checking);
	QCOMPARE(transfer.to(), &savings);
	QCOMPARE(transfer.withdrawal(), 18.5);
	QCOMPARE(transfer.deposit(), 18.5);
	QCOMPARE(transfer.quantity(), 1.0);
	QVERIFY(transfer.description().isEmpty());
}

void XmlTest::invalidTransaction_data() {
	QTest::addColumn<QByteArray>("fragment");
	QTest::newRow("invalid-date")
		<< QByteArray("<transfer date='2025-02-29' from='10' to='20' amount='18.5'/>");
	QTest::newRow("missing-account")
		<< QByteArray("<transfer date='2025-01-15' from='10' amount='18.5'/>");
}

void XmlTest::invalidTransaction() {
	QFETCH(QByteArray, fragment);
	Budget budget;
	AssetsAccount checking(&budget, ASSETS_TYPE_CURRENT, "Checking");
	AssetsAccount savings(&budget, ASSETS_TYPE_SAVINGS, "Savings");
	budget.assetsAccounts_id.insert(10, &checking);
	budget.assetsAccounts_id.insert(20, &savings);

	QXmlStreamReader reader(fragment);
	QVERIFY(reader.readNextStartElement());
	bool valid = true;
	Transfer transfer(&budget, &reader, &valid);
	QVERIFY(!valid);
}

int main(int argc, char **argv) {
	return runWithTemporaryProfile<XmlTest>(argc, argv);
}

#include "tst_xml.moc"
