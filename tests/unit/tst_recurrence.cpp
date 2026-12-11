#include <QtTest>

#include "recurrence.h"

class RecurrenceTest : public QObject {
	Q_OBJECT

private slots:
	void monthlyOccurrence_data();
	void monthlyOccurrence();
	void nextAndPreviousCanIncludeTheQueryDate();
	void weeklyRecurrenceUsesSelectedDaysAndWeekInterval();
	void consecutiveExceptionsAreSkippedInBothDirections();
	void occurrenceCountLimitsTheSchedule();
	void weekendAdjustmentCrossesMonthBoundary_data();
	void weekendAdjustmentCrossesMonthBoundary();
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

void RecurrenceTest::nextAndPreviousCanIncludeTheQueryDate() {
	MonthlyRecurrence recurrence(static_cast<Budget *>(nullptr));
	const QDate start(2025, 1, 31);
	const QDate query(2025, 3, 31);
	recurrence.setOnDay(start, QDate(), 31, WEEKEND_HANDLING_NONE, 1);

	QCOMPARE(recurrence.nextOccurrence(query, true), query);
	QCOMPARE(recurrence.prevOccurrence(query, true), query);
	QCOMPARE(recurrence.nextOccurrence(query, false), QDate(2025, 5, 31));
	QCOMPARE(recurrence.prevOccurrence(query, false), start);
	QVERIFY(!recurrence.prevOccurrence(start).isValid());
}

void RecurrenceTest::weeklyRecurrenceUsesSelectedDaysAndWeekInterval() {
	WeeklyRecurrence recurrence(static_cast<Budget *>(nullptr));
	const QDate firstTuesday(2025, 1, 7);
	const QDate firstFriday(2025, 1, 10);
	const QDate nextTuesday(2025, 1, 21);
	recurrence.set(firstTuesday, QDate(), false, true, false, false, true, false, false, 2);

	QCOMPARE(recurrence.nextOccurrence(firstTuesday), firstFriday);
	QCOMPARE(recurrence.nextOccurrence(firstFriday), nextTuesday);
	QCOMPARE(recurrence.nextOccurrence(nextTuesday), QDate(2025, 1, 24));
}

void RecurrenceTest::consecutiveExceptionsAreSkippedInBothDirections() {
	DailyRecurrence recurrence(static_cast<Budget *>(nullptr));
	const QDate start(2025, 1, 10);
	recurrence.set(start, QDate(), 1);
	recurrence.addException(start.addDays(1));
	recurrence.addException(start.addDays(2));

	QCOMPARE(recurrence.nextOccurrence(start), start.addDays(3));
	QCOMPARE(recurrence.prevOccurrence(start.addDays(3)), start);
	QCOMPARE(recurrence.countOccurrences(start, start.addDays(4)), 3);
}

void RecurrenceTest::occurrenceCountLimitsTheSchedule() {
	MonthlyRecurrence recurrence(static_cast<Budget *>(nullptr));
	const QDate start(2025, 1, 31);
	const QDate second(2025, 3, 31);
	const QDate last(2025, 5, 31);
	recurrence.setOnDay(start, QDate(), 31, WEEKEND_HANDLING_NONE, 1, 3);

	QCOMPARE(recurrence.firstOccurrence(), start);
	QCOMPARE(recurrence.nextOccurrence(start), second);
	QCOMPARE(recurrence.nextOccurrence(second), last);
	QCOMPARE(recurrence.lastOccurrence(), last);
	QCOMPARE(recurrence.countOccurrences(start, last), 3);
	QVERIFY(!recurrence.nextOccurrence(last).isValid());
}

void RecurrenceTest::weekendAdjustmentCrossesMonthBoundary_data() {
	QTest::addColumn<QDate>("start");
	QTest::addColumn<int>("dayOfMonth");
	QTest::addColumn<int>("weekendHandling");
	QTest::addColumn<QDate>("expected");
	QTest::newRow("saturday-moves-to-previous-month")
		<< QDate(2025, 1, 1) << 1 << int(WEEKEND_HANDLING_BEFORE) << QDate(2025, 1, 31);
	QTest::newRow("sunday-moves-to-next-month")
		<< QDate(2025, 7, 31) << 31 << int(WEEKEND_HANDLING_AFTER) << QDate(2025, 9, 1);
}

void RecurrenceTest::weekendAdjustmentCrossesMonthBoundary() {
	QFETCH(QDate, start);
	QFETCH(int, dayOfMonth);
	QFETCH(int, weekendHandling);
	QFETCH(QDate, expected);

	MonthlyRecurrence recurrence(static_cast<Budget *>(nullptr));
	recurrence.setOnDay(start, QDate(), dayOfMonth, static_cast<WeekendHandling>(weekendHandling), 1);
	QCOMPARE(recurrence.nextOccurrence(start), expected);
}

QTEST_APPLESS_MAIN(RecurrenceTest)

#include "tst_recurrence.moc"
