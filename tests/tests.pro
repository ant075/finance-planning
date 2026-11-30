QT += testlib
CONFIG += console c++17 testcase
TEMPLATE = app
TARGET = finance-planning-tests
INCLUDEPATH += ../src
SOURCES += core_tests.cpp ../src/domain/money.cpp ../src/domain/rationalmoney.cpp ../src/domain/amountconversionservice.cpp
