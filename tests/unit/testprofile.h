#pragma once

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

template<class Test, class Application = QCoreApplication>
int runWithTemporaryProfile(int argc, char **argv) {
	QTemporaryDir profile;
	if (!profile.isValid()) {
		qCritical("Could not create a temporary unit test profile.");
		return 1;
	}

	qputenv("XDG_DATA_HOME", QFile::encodeName(profile.filePath("data")));
	Application app(argc, argv);
	QCoreApplication::setOrganizationName("SuperEqonomizeTests");
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile.filePath("config"));
	QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, profile.filePath("system-config"));

	Test test;
	return QTest::qExec(&test, argc, argv);
}
