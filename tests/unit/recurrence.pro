TEMPLATE = app
TARGET = tst_recurrence
QT += network testlib
QT -= gui
CONFIG += testcase console

INCLUDEPATH += ../../src
SOURCES += tst_recurrence.cpp ../../src/recurrence.cpp
