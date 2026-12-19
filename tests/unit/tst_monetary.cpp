#include <QApplication>

#include "budget.h"
#include "eqonomizevalueedit.h"
#include "testprofile.h"

class MonetaryTest : public QObject {
	Q_OBJECT

private slots:
	void localizedAmounts_data();
	void localizedAmounts();
	void expressionPrecedence_data();
	void expressionPrecedence();
	void invalidExpression_data();
	void invalidExpression();
	void fixupRoundsToConfiguredPrecision();
};

class TestValueEdit : public EqonomizeValueEdit {
public:
	explicit TestValueEdit(Budget &budget)
		: EqonomizeValueEdit(0.0, 2, true, true, nullptr, &budget) {}

	using EqonomizeValueEdit::fixup_sub;
};

static void setMonetaryLocale(Budget &budget, const QLocale &locale) {
	budget.monetary_decimal_separator = locale.decimalPoint();
	budget.monetary_group_separator = locale.groupSeparator();
	budget.monetary_negative_sign = locale.negativeSign();
	budget.monetary_positive_sign = locale.positiveSign();
}

void MonetaryTest::localizedAmounts_data() {
	QTest::addColumn<QString>("locale");
	QTest::addColumn<QString>("input");
	QTest::addColumn<double>("expected");
	QTest::newRow("decimal-point") << QString("en_US") << QString("1,234.50") << 1234.50;
	QTest::newRow("decimal-comma") << QString("de_DE") << QString("1.234,50") << 1234.50;
	QTest::newRow("negative") << QString("de_DE") << QString("-1.234,50") << -1234.50;
}

void MonetaryTest::localizedAmounts() {
	QFETCH(QString, locale);
	QFETCH(QString, input);
	QFETCH(double, expected);

	Budget budget;
	setMonetaryLocale(budget, QLocale(locale));
	TestValueEdit editor(budget);
	QStringList errors;
	bool calculated = false;

	QCOMPARE(editor.valueFromText(input), expected);
	QCOMPARE(editor.fixup_sub(input, errors, calculated), expected);
	QVERIFY2(errors.isEmpty(), qPrintable(errors.join("\n")));
	QVERIFY(!calculated);
}

void MonetaryTest::expressionPrecedence_data() {
	QTest::addColumn<QString>("input");
	QTest::addColumn<double>("expected");
	QTest::newRow("multiplication-before-addition") << QString("2+3*4") << 14.0;
	QTest::newRow("parentheses") << QString("(2+3)*4") << 20.0;
	QTest::newRow("precedence-with-decimal-comma") << QString("1,5+2*3") << 7.5;
}

void MonetaryTest::expressionPrecedence() {
	QFETCH(QString, input);
	QFETCH(double, expected);

	Budget budget;
	setMonetaryLocale(budget, QLocale("de_DE"));
	TestValueEdit editor(budget);
	QStringList errors;
	bool calculated = false;

	QCOMPARE(editor.fixup_sub(input, errors, calculated), expected);
	QVERIFY2(errors.isEmpty(), qPrintable(errors.join("\n")));
	QVERIFY(calculated);
}

void MonetaryTest::invalidExpression_data() {
	QTest::addColumn<QString>("input");
	QTest::addColumn<QString>("expectedError");
	QTest::newRow("division-by-zero") << QString("10/0") << QString("Division by zero.");
	QTest::newRow("missing-denominator") << QString("10/") << QString("Empty denominator.");
}

void MonetaryTest::invalidExpression() {
	QFETCH(QString, input);
	QFETCH(QString, expectedError);

	Budget budget;
	setMonetaryLocale(budget, QLocale("en_US"));
	TestValueEdit editor(budget);
	QStringList errors;
	bool calculated = false;
	editor.fixup_sub(input, errors, calculated);

	QVERIFY2(errors.contains(expectedError), qPrintable(errors.join("\n")));
}

void MonetaryTest::fixupRoundsToConfiguredPrecision() {
	Budget budget;
	setMonetaryLocale(budget, QLocale("de_DE"));
	TestValueEdit editor(budget);
	QString input("10/6");

	editor.fixup(input);
	QCOMPARE(input, QString("+1,67"));
	QCOMPARE(editor.valueFromText(input), 1.67);

	editor.setPrecision(3);
	input = "10/6";
	editor.fixup(input);
	QCOMPARE(input, QString("+1,667"));
	QCOMPARE(editor.valueFromText(input), 1.667);
}

int main(int argc, char **argv) {
	if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) qputenv("QT_QPA_PLATFORM", "offscreen");
	QLocale::setDefault(QLocale::c());
	return runWithTemporaryProfile<MonetaryTest, QApplication>(argc, argv);
}

#include "tst_monetary.moc"
