TARGET = harbour-felisbattery

CONFIG += sailfishapp c++11 sailfishapp_i18n
QT += core qml quick
!isEmpty(FELISBATTERY_BUILD_VERSION): DEFINES += FELISBATTERY_BUILD_VERSION=$$FELISBATTERY_BUILD_VERSION

# Preserve SDK flags and explicitly harden the executable.
QMAKE_CXXFLAGS -= -fstack-protector
QMAKE_CXXFLAGS_RELEASE -= -fstack-protector
QMAKE_CXXFLAGS += -fPIC
QMAKE_CXXFLAGS_RELEASE += -fstack-protector-strong
QMAKE_CXXFLAGS_DEBUG += -fstack-protector-strong
QMAKE_LFLAGS += -pie -Wl,-z,relro,-z,now,-z,noexecstack

SOURCES += \
    src/main.cpp \
    src/batterymonitor.cpp

HEADERS += \
    src/batterymonitor.h

DISTFILES += \
    harbour-felisbattery.desktop \
    qml/harbour-felisbattery.qml \
    qml/pages/MainPage.qml \
    qml/pages/TechnicalPage.qml \
    qml/pages/AboutPage.qml \
    qml/components/CompactValue.qml \
    qml/components/LeftPageHeader.qml \
    qml/components/LeftSectionHeader.qml \
    qml/cover/CoverPage.qml \
    rpm/harbour-felisbattery.spec \
    rpm/harbour-felisbattery.changes \
    translations/*.ts \
    README.md \
    tests/batterymonitor-test.pro \
    tests/tst_batterymonitor.cpp \
    docs/maintenance-1.0.1.md \
    LICENSE

TRANSLATIONS += translations/harbour-felisbattery-cs.ts

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172
