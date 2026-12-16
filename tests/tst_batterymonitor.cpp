#include <QtTest>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include "batterymonitor.h"

class BatteryMonitorTest : public QObject
{
    Q_OBJECT
private:
    static void supply(const QTemporaryDir &root, const QString &name, const QByteArray &data)
    {
        const QString path = root.path() + "/" + name;
        QVERIFY(QDir().mkpath(path));
        QFile f(path + "/uevent");
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QCOMPARE(f.write(data), qint64(data.size()));
    }

    static QString field(const BatteryMonitor &m, const QString &key)
    {
        return m.summary().value(key).toString();
    }

private slots:
    void missing()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        BatteryMonitor m(nullptr, root.path());
        for (const QString &key : QStringList{"capacity", "current", "averageCurrent",
             "voltage", "power", "temperature", "charge", "full", "design",
             "condition", "cycles", "inputVoltage", "inputCurrent", "inputPower",
             "sourceConnected", "chargingMode", "status"})
            QCOMPARE(field(m, key), QStringLiteral("—"));
        QVERIFY(!m.jp2026Diagnostics());
    }

    void realZero()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "battery", "POWER_SUPPLY_CAPACITY=0\nPOWER_SUPPLY_CURRENT_NOW=0\n"
            "POWER_SUPPLY_CURRENT_AVG=0\nPOWER_SUPPLY_VOLTAGE_NOW=4000000\n"
            "POWER_SUPPLY_TEMP=0\nPOWER_SUPPLY_CHARGE_COUNTER=0\nPOWER_SUPPLY_CYCLE_COUNT=0\n"
            "POWER_SUPPLY_CHARGE_FULL=0\nPOWER_SUPPLY_CHARGE_FULL_DESIGN=5000000\n"
            "POWER_SUPPLY_STATUS=Discharging\n");
        BatteryMonitor m(nullptr, root.path());
        QCOMPARE(field(m, "capacity"), QStringLiteral("0 %"));
        QCOMPARE(field(m, "current"), QStringLiteral("0 mA"));
        QCOMPARE(field(m, "averageCurrent"), QStringLiteral("0 mA"));
        QCOMPARE(field(m, "voltage"), QStringLiteral("4.000 V"));
        QCOMPARE(field(m, "power"), QStringLiteral("0.00 W"));
        QCOMPARE(field(m, "temperature"), QStringLiteral("0.0 °C"));
        QCOMPARE(field(m, "charge"), QStringLiteral("0 mAh"));
        QCOMPARE(field(m, "full"), QStringLiteral("0 mAh"));
        QCOMPARE(field(m, "condition"), QStringLiteral("0 %"));
        QCOMPARE(field(m, "cycles"), QStringLiteral("0"));
    }

    void malformedAndDerived()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "battery", "POWER_SUPPLY_CAPACITY=101\nPOWER_SUPPLY_CURRENT_NOW=invalid\n"
            "POWER_SUPPLY_CURRENT_AVG=nan\nPOWER_SUPPLY_VOLTAGE_NOW=4100000\n"
            "POWER_SUPPLY_CHARGE_FULL_DESIGN=5450000\nPOWER_SUPPLY_CYCLE_COUNT=-1\n");
        BatteryMonitor m(nullptr, root.path());
        for (const QString &key : QStringList{"capacity", "current", "averageCurrent",
             "power", "condition", "cycles"})
            QCOMPARE(field(m, key), QStringLiteral("—"));
        QCOMPARE(field(m, "voltage"), QStringLiteral("4.100 V"));
    }

    void dischargingAndCapacityMismatch()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "battery", "POWER_SUPPLY_CAPACITY=80\nPOWER_SUPPLY_STATUS=Discharging\n"
            "POWER_SUPPLY_CURRENT_NOW=-500000\nPOWER_SUPPLY_VOLTAGE_NOW=4000000\n"
            "POWER_SUPPLY_CHARGE_FULL=5000000\nPOWER_SUPPLY_CHARGE_FULL_DESIGN=5450000\n");
        for (const QString &name : QStringList{"primary_chg", "primary_dvchg", "mtk-master-charger"})
            supply(root, name, "POWER_SUPPLY_ONLINE=0\n");
        BatteryMonitor m(nullptr, root.path());
        QVERIFY(m.jp2026Diagnostics());
        QCOMPARE(field(m, "current"), QStringLiteral("-500 mA"));
        QCOMPARE(field(m, "power"), QStringLiteral("-2.00 W"));
        QCOMPARE(field(m, "sourceConnected"), QStringLiteral("No"));
        QCOMPARE(field(m, "chargingMode"), QStringLiteral("On battery"));
        QVERIFY(m.summary().value("fullCapacityMismatch").toBool());
        QVERIFY(!m.summary().value("designCapacityMismatch").toBool());
        QCOMPARE(field(m, "full"), QStringLiteral("5000 mAh"));
    }

    void directCharging()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "battery", "POWER_SUPPLY_STATUS=Charging\n");
        supply(root, "primary_dvchg", "POWER_SUPPLY_ONLINE=1\nPOWER_SUPPLY_STATUS=Charging\n"
            "POWER_SUPPLY_VOLTAGE_NOW=9000000\nPOWER_SUPPLY_CURRENT_NOW=2000000\n");
        BatteryMonitor m(nullptr, root.path());
        QCOMPARE(field(m, "chargingMode"), QStringLiteral("Direct charging"));
        QCOMPARE(field(m, "inputVoltage"), QStringLiteral("9.000 V"));
        QCOMPARE(field(m, "inputCurrent"), QStringLiteral("2.00 A"));
        QCOMPARE(field(m, "inputPower"), QStringLiteral("18.00 W"));
        supply(root, "primary_dvchg", "POWER_SUPPLY_ONLINE=1\nPOWER_SUPPLY_STATUS=Charging\n"
            "POWER_SUPPLY_VOLTAGE_NOW=9000000\n");
        m.refresh();
        QCOMPARE(field(m, "inputCurrent"), QStringLiteral("—"));
        QCOMPARE(field(m, "inputPower"), QStringLiteral("—"));
    }

    void standardChargingAndFull()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "battery", "POWER_SUPPLY_STATUS=Charging\n");
        supply(root, "primary_chg", "POWER_SUPPLY_ONLINE=1\nPOWER_SUPPLY_STATUS=Charging\n"
            "POWER_SUPPLY_USB_TYPE=SDP [DCP] CDP\n");
        supply(root, "mtk-master-charger", "POWER_SUPPLY_ONLINE=1\nPOWER_SUPPLY_VOLTAGE_NOW=4515\n");
        BatteryMonitor m(nullptr, root.path());
        QCOMPARE(field(m, "chargingMode"), QStringLiteral("Standard charging"));
        QCOMPARE(field(m, "usbType"), QStringLiteral("DCP"));
        QCOMPARE(field(m, "inputVoltage"), QStringLiteral("4.515 V"));
        QCOMPARE(field(m, "inputCurrent"), QStringLiteral("—"));
        QCOMPARE(field(m, "inputPower"), QStringLiteral("—"));
        supply(root, "battery", "POWER_SUPPLY_STATUS=Full\n");
        m.refresh();
        QCOMPARE(field(m, "chargingMode"), QStringLiteral("Source connected, not charging"));
    }

    void connectedWithoutStatus()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "mtk-master-charger", "POWER_SUPPLY_ONLINE=1\n");
        BatteryMonitor m(nullptr, root.path());
        QCOMPARE(field(m, "sourceConnected"), QStringLiteral("Yes"));
        QCOMPARE(field(m, "chargingMode"), QStringLiteral("—"));
        QCOMPARE(field(m, "coverStatus"), QStringLiteral("—"));
    }

    void diagnosticsPrivacyAndFreshness()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "battery", "POWER_SUPPLY_CAPACITY=42\nPOWER_SUPPLY_SERIAL_NUMBER=ABC-SECRET\n"
            "POWER_SUPPLY_MODEL_NAME=PRIVATE-MODEL\nPOWER_SUPPLY_CUSTOM_ID=12345678\n"
            "POWER_SUPPLY_STATUS=<b>private-status</b>\n");
        supply(root, "private-supply", "POWER_SUPPLY_NAME=private-supply\nPOWER_SUPPLY_TEMP=0\n");
        BatteryMonitor m(nullptr, root.path());
        QVERIFY(!m.shortReport().contains("private-status"));
        const QString raw = m.technicalSnapshot();
        QVERIFY(raw.contains("ABC-SECRET"));
        QVERIFY(raw.contains("private-supply"));
        supply(root, "battery", "POWER_SUPPLY_CAPACITY=43\nPOWER_SUPPLY_SERIAL_NUMBER=ABC-SECRET\n"
            "POWER_SUPPLY_MODEL_NAME=PRIVATE-MODEL\nPOWER_SUPPLY_CUSTOM_ID=12345678\n");
        const QString exported = m.diagnosticReport();
        QVERIFY(exported.startsWith("FelisBattery 1.0.1-1"));
        QVERIFY(exported.contains("POWER_SUPPLY_CAPACITY=43"));
        QVERIFY(exported.contains("POWER_SUPPLY_TEMP=0"));
        QVERIFY(exported.contains("other fields omitted for privacy"));
        for (const QString &secret : QStringList{"ABC-SECRET","PRIVATE-MODEL","12345678","private-supply"})
            QVERIFY(!exported.contains(secret));
        QCOMPARE(field(m, "capacity"), QStringLiteral("43 %"));
    }

    void oversizedUevent()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        supply(root, "battery", QByteArray("POWER_SUPPLY_CAPACITY=60\n") + QByteArray(65536, 'x'));
        BatteryMonitor m(nullptr, root.path());
        QCOMPARE(field(m, "capacity"), QStringLiteral("—"));
        QVERIFY(m.technicalSnapshot().isEmpty());
    }
};

QTEST_GUILESS_MAIN(BatteryMonitorTest)
#include "tst_batterymonitor.moc"
