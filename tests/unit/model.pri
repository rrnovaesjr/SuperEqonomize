TEMPLATE = app
QT += network testlib
QT -= gui
CONFIG += testcase console

INCLUDEPATH += ../../src
DEFINES += DATA_DIR=\\\":/test-data\\\" VERSION=\\\"unit-test\\\"
SOURCES += ../../src/account.cpp \
           ../../src/budget.cpp \
           ../../src/currency.cpp \
           ../../src/recurrence.cpp \
           ../../src/security.cpp \
           ../../src/transaction.cpp
