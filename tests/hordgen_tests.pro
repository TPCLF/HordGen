QT += core testlib

CONFIG += c++17 testcase
TEMPLATE = app
TARGET = hordgen_tests

INCLUDEPATH += ../src

HEADERS += ../src/backend.h
SOURCES += hordgen_tests.cpp ../src/backend.cpp
RESOURCES += ../src/resources.qrc
