QT += core gui testlib
CONFIG += console testcase c++11
CONFIG -= app_bundle
TARGET = tst_batterymonitor
DEFINES += FELISBATTERY_BUILD_VERSION=1.0.1-1
SOURCES += tst_batterymonitor.cpp ../src/batterymonitor.cpp
HEADERS += ../src/batterymonitor.h
INCLUDEPATH += ../src
