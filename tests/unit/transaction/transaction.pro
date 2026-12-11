TEMPLATE = app
TARGET = tst_transaction
QT += network testlib
QT -= gui
CONFIG += testcase console

INCLUDEPATH += ../../../src
DEFINES += DATA_DIR=\\\":/test-data\\\" VERSION=\\\"unit-test\\\"
SOURCES += tst_transaction.cpp \
           ../../../src/account.cpp \
           ../../../src/budget.cpp \
           ../../../src/currency.cpp \
           ../../../src/recurrence.cpp \
           ../../../src/security.cpp \
           ../../../src/transaction.cpp
