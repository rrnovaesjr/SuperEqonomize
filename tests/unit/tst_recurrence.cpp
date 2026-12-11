#include <QtTest>

#include "recurrence.h"

class RecurrenceTest : public QObject {
	Q_OBJECT

private slots:
	void monthlyOccurrence_data();
	void monthlyOccurrence();
};

void RecurrenceTest::monthlyOccurrence_data() {
	QTest::addColumn<QDate>("start");
	QTest::addColumn<QDate>("end");
	QTest::addColumn<int>("dayOfMonth");
	QTest::addColumn<QDate>("after");
	QTest::addColumn<QDate>("expected");

	QTest::newRow("day-31-skips-short-month")
		<< QDate(2025, 1, 31) << QDate() << 31 << QDate(2025, 1, 31) << QDate(2025, 3, 31);
	QTest::newRow("day-29-occurs-in-leap-year")
		<< QDate(2024, 1, 29) << QDate() << 29 << QDate(2024, 1, 29) << QDate(2024, 2, 29);
	QTest::newRow("day-29-skips-non-leap-february")
		<< QDate(2025, 1, 29) << QDate() << 29 << QDate(2025, 1, 29) << QDate(2025, 3, 29);
	QTest::newRow("occurrence-on-end-date")
		<< QDate(2025, 1, 15) << QDate(2025, 3, 15) << 15 << QDate(2025, 2, 15) << QDate(2025, 3, 15);
	QTest::newRow("no-occurrence-past-end-date")
		<< QDate(2025, 1, 15) << QDate(2025, 3, 14) << 15 << QDate(2025, 2, 15) << QDate();
}

void RecurrenceTest::monthlyOccurrence() {
	QFETCH(QDate, start);
	QFETCH(QDate, end);
	QFETCH(int, dayOfMonth);
	QFETCH(QDate, after);
	QFETCH(QDate, expected);

	Budget *budget = nullptr;
	MonthlyRecurrence recurrence(budget);
	recurrence.setOnDay(start, end, dayOfMonth, WEEKEND_HANDLING_NONE, 1);
	QCOMPARE(recurrence.nextOccurrence(after), expected);
}

QTEST_APPLESS_MAIN(RecurrenceTest)

#include "tst_recurrence.moc"
