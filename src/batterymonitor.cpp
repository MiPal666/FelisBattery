#include "batterymonitor.h"

#include <QDateTime>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QSet>
#include <limits>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringList>
#include <QtMath>

static const double MISSING = std::numeric_limits<double>::quiet_NaN();
static const QString UNAVAILABLE = QStringLiteral("—");
#define FB_STRINGIFY_IMPL(x) #x
#define FB_STRINGIFY(x) FB_STRINGIFY_IMPL(x)
#ifndef FELISBATTERY_BUILD_VERSION
#define FELISBATTERY_BUILD_VERSION unknown
#endif

static QString safeEnum(const QString &s)
{
    static const QSet<QString> allowed = {
        QStringLiteral("Charging"), QStringLiteral("Discharging"), QStringLiteral("Full"),
        QStringLiteral("Not charging"), QStringLiteral("Unknown"), QStringLiteral("Good"),
        QStringLiteral("Overheat"), QStringLiteral("Dead"), QStringLiteral("Over voltage"),
        QStringLiteral("Unspecified failure"), QStringLiteral("Cold"), QStringLiteral("Li-ion"),
        QStringLiteral("Li-poly"), QStringLiteral("Battery"), QStringLiteral("USB"),
        QStringLiteral("Mains"), QStringLiteral("USB_PD"), QStringLiteral("USB_DCP"),
        QStringLiteral("USB_CDP"), QStringLiteral("USB_ACA"), QStringLiteral("USB_C"),
        QStringLiteral("SDP"), QStringLiteral("DCP"), QStringLiteral("CDP"), QStringLiteral("ACA"),
        QStringLiteral("C"), QStringLiteral("PD"), QStringLiteral("PD_DRP"), QStringLiteral("PD_PPS"),
        QStringLiteral("BrickID"), QStringLiteral("Wireless"), QStringLiteral("USB_PD_DRP")
    };
    return allowed.contains(s) ? s : UNAVAILABLE;
}
static const double JOLLA_PUBLISHED_BATTERY_CAPACITY_MAH = 5450.0;

BatteryMonitor::BatteryMonitor(QObject *parent, const QString &powerRoot)
    : QObject(parent),
      m_jp2026Diagnostics(false), m_powerRoot(powerRoot)
{
    connect(&m_timer, &QTimer::timeout, this, &BatteryMonitor::refresh);
    if (auto *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        connect(app, &QGuiApplication::applicationStateChanged, this, &BatteryMonitor::updateInterval);
        // The constructor performs exactly one initial read.
        if (app->applicationState() != Qt::ApplicationSuspended)
            m_timer.start(app->applicationState() == Qt::ApplicationActive ? 2000 : 10000);
    } else {
        m_timer.setInterval(2000);
        m_timer.start();
    }
    refresh();
}

void BatteryMonitor::updateInterval(Qt::ApplicationState state)
{
    if (state == Qt::ApplicationSuspended) {
        m_timer.stop();
        return;
    }
    m_timer.start(state == Qt::ApplicationActive ? 2000 : 10000);
    if (state == Qt::ApplicationActive)
        refresh();
}

QString BatteryMonitor::appVersion() const
{
    return QString::fromLatin1(FB_STRINGIFY(FELISBATTERY_BUILD_VERSION));
}

QString BatteryMonitor::readTextFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();

    const QByteArray bytes = file.read(65537);
    if (bytes.size() > 65536 || file.error() != QFileDevice::NoError)
        return QString();
    return QString::fromUtf8(bytes).trimmed();
}

BatteryMonitor::SupplyData BatteryMonitor::readUevent(const QString &supplyName)
{
    SupplyData result;
    const QString text = readTextFile(m_powerRoot + QLatin1Char('/') + supplyName + QStringLiteral("/uevent"));
    m_rawUevents.insert(supplyName, text);

    const QStringList lines = text.split(QLatin1Char('\n'), QString::SkipEmptyParts);
    for (const QString &line : lines) {
        const int pos = line.indexOf(QLatin1Char('='));
        if (pos <= 0)
            continue;

        QString key = line.left(pos);
        if (key.startsWith(QStringLiteral("POWER_SUPPLY_")))
            key.remove(0, 13);

        result.insert(key, line.mid(pos + 1));
    }

    return result;
}

qlonglong BatteryMonitor::integerValue(const SupplyData &data, const QString &key, qlonglong fallback)
{
    bool ok = false;
    const qlonglong result = data.value(key).toLongLong(&ok);
    return ok ? result : fallback;
}

double BatteryMonitor::realValue(const SupplyData &data, const QString &key, double divisor, double fallback)
{
    bool ok = false;
    const double raw = data.value(key).toDouble(&ok);
    return ok && qIsFinite(raw) && divisor != 0.0 ? raw / divisor : fallback;
}

QString BatteryMonitor::value(const SupplyData &data, const QString &key, const QString &fallback)
{
    return data.contains(key) ? data.value(key) : fallback;
}

QString BatteryMonitor::selectedUsbType(const SupplyData &data)
{
    const QString usb = data.value(QStringLiteral("USB_TYPE"));
    QRegularExpression re(QStringLiteral("\\[([^\\]]+)\\]"));
    const QRegularExpressionMatch match = re.match(usb);
    if (match.hasMatch())
        return match.captured(1);

    return usb.isEmpty() ? QStringLiteral("—") : usb;
}

QString BatteryMonitor::fmt(double number, int decimals)
{
    return QString::number(number, 'f', decimals);
}

QString BatteryMonitor::fmtCurrent(double amps)
{
    if (!qIsFinite(amps)) return UNAVAILABLE;
    if (qAbs(amps) < 1.0)
        return QStringLiteral("%1 mA").arg(fmt(amps * 1000.0, 0));

    return QStringLiteral("%1 A").arg(fmt(amps, 2));
}

QString BatteryMonitor::fmtPower(double watts)
{
    return qIsFinite(watts) ? QStringLiteral("%1 W").arg(fmt(watts, 2)) : UNAVAILABLE;
}

QString BatteryMonitor::fmtVoltage(double volts)
{
    return qIsFinite(volts) ? QStringLiteral("%1 V").arg(fmt(volts, 3)) : UNAVAILABLE;
}

QString BatteryMonitor::fmtTemperature(double celsius)
{
    return qIsFinite(celsius) ? QStringLiteral("%1 °C").arg(fmt(celsius, 1)) : UNAVAILABLE;
}

double BatteryMonitor::chargerVoltageToVolts(qlonglong raw)
{
    if (raw < 0)
        return MISSING;

    // Most power_supply drivers use µV. The MTK master charger on JP2026
    // reports VOLTAGE_NOW in mV (e.g. 4515 or 8766), so handle both.
    if (raw < 100000)
        return raw / 1000.0;

    return raw / 1000000.0;
}

void BatteryMonitor::buildSummary(const SupplyData &battery,
                                  const SupplyData &primary,
                                  const SupplyData &direct,
                                  const SupplyData &master)
{
    QVariantMap s;

    const qlonglong rawCapacity = integerValue(battery, QStringLiteral("CAPACITY"), -1);
    const int capacity = rawCapacity >= 0 && rawCapacity <= 100 ? static_cast<int>(rawCapacity) : -1;
    const QString rawStatus = value(battery, QStringLiteral("STATUS"), UNAVAILABLE);
    const bool batteryStatusKnown = rawStatus.compare(QStringLiteral("Charging"), Qt::CaseInsensitive) == 0
            || rawStatus.compare(QStringLiteral("Discharging"), Qt::CaseInsensitive) == 0
            || rawStatus.compare(QStringLiteral("Full"), Qt::CaseInsensitive) == 0
            || rawStatus.compare(QStringLiteral("Not charging"), Qt::CaseInsensitive) == 0;
    const double current = realValue(battery, QStringLiteral("CURRENT_NOW"), 1000000.0, MISSING);
    const double currentAvg = realValue(battery, QStringLiteral("CURRENT_AVG"), 1000000.0, MISSING);
    const double voltage = realValue(battery, QStringLiteral("VOLTAGE_NOW"), 1000000.0, MISSING);
    const double power = voltage * current;
    const double temp = realValue(battery, QStringLiteral("TEMP"), 10.0, MISSING);

    const double counterMah = realValue(battery, QStringLiteral("CHARGE_COUNTER"), 1000.0, MISSING);
    const double fullMah = realValue(battery, QStringLiteral("CHARGE_FULL"), 1000.0, MISSING);
    const double designMah = realValue(battery, QStringLiteral("CHARGE_FULL_DESIGN"), 1000.0, MISSING);
    const double condition = designMah > 0.0 && fullMah >= 0.0 ? (fullMah / designMah) * 100.0 : MISSING;

    // Jolla's published Jolla Phone 2026 specification lists a 5450 mAh battery.
    // Keep displaying the kernel values unchanged; only flag a mismatch in the UI.
    const bool fullCapacityMismatch = m_jp2026Diagnostics
            && fullMah > 0.0
            && qAbs(fullMah - JOLLA_PUBLISHED_BATTERY_CAPACITY_MAH) >= 0.5;
    const bool designCapacityMismatch = m_jp2026Diagnostics
            && designMah > 0.0
            && qAbs(designMah - JOLLA_PUBLISHED_BATTERY_CAPACITY_MAH) >= 0.5;

    const qlonglong directState = integerValue(direct, QStringLiteral("ONLINE"), -1);
    const bool directOnline = directState == 1;
    const bool directCharging = directOnline
            && value(direct, QStringLiteral("STATUS")).compare(QStringLiteral("Charging"), Qt::CaseInsensitive) == 0;

    const qlonglong primaryState = integerValue(primary, QStringLiteral("ONLINE"), -1);
    const bool primaryOnline = primaryState == 1;
    const bool primaryCharging =
            value(primary, QStringLiteral("STATUS")).compare(QStringLiteral("Charging"), Qt::CaseInsensitive) == 0;

    const qlonglong masterState = integerValue(master, QStringLiteral("ONLINE"), -1);
    const bool masterOnline = masterState == 1;
    const bool batteryCharging = rawStatus.compare(QStringLiteral("Charging"), Qt::CaseInsensitive) == 0;
    const bool sourceConnected = masterOnline || primaryOnline || directOnline || batteryCharging;
    const bool sourceKnown = sourceConnected || (masterState == 0 && primaryState == 0 && directState == 0);

    QString statusUi;
    if (rawStatus.compare(QStringLiteral("Charging"), Qt::CaseInsensitive) == 0)
        statusUi = tr("Charging");
    else if (rawStatus.compare(QStringLiteral("Discharging"), Qt::CaseInsensitive) == 0)
        statusUi = tr("Discharging");
    else if (rawStatus.compare(QStringLiteral("Full"), Qt::CaseInsensitive) == 0)
        statusUi = tr("Full");
    else if (rawStatus.compare(QStringLiteral("Not charging"), Qt::CaseInsensitive) == 0)
        statusUi = tr("Not charging");
    else
        statusUi = safeEnum(rawStatus) == UNAVAILABLE ? UNAVAILABLE : tr("Unknown");

    QString chargingModeUi;
    QString chargingModeExport;
    QString activePath;
    if (batteryCharging && directCharging) {
        chargingModeUi = tr("Direct charging");
        chargingModeExport = QStringLiteral("Direct charging");
        activePath = QStringLiteral("primary_dvchg");
    } else if (batteryCharging && primaryCharging) {
        chargingModeUi = tr("Standard charging");
        chargingModeExport = QStringLiteral("Standard charging");
        activePath = QStringLiteral("primary_chg");
    } else if (batteryCharging) {
        chargingModeUi = tr("Charging");
        chargingModeExport = QStringLiteral("Charging");
        activePath = tr("Unknown");
    } else if (sourceConnected && batteryStatusKnown) {
        chargingModeUi = tr("Source connected, not charging");
        chargingModeExport = QStringLiteral("Source connected, not charging");
        activePath = QStringLiteral("—");
    } else if (sourceKnown && !sourceConnected) {
        chargingModeUi = tr("On battery");
        chargingModeExport = QStringLiteral("On battery");
        activePath = QStringLiteral("—");
    } else {
        chargingModeUi = UNAVAILABLE;
        chargingModeExport = UNAVAILABLE;
        activePath = UNAVAILABLE;
    }

    QString usbType = selectedUsbType(primary);
    if (usbType == QStringLiteral("—") || usbType == QStringLiteral("Unknown")) {
        const QString masterType = selectedUsbType(master);
        if (masterType != QStringLiteral("—"))
            usbType = masterType;
    }

    double inputVoltage = MISSING;
    double inputCurrent = MISSING;

    if (directCharging) {
        inputVoltage = realValue(direct, QStringLiteral("VOLTAGE_NOW"), 1000000.0, MISSING);
        inputCurrent = realValue(direct, QStringLiteral("CURRENT_NOW"), 1000000.0, MISSING);
    } else if (masterOnline) {
        inputVoltage = chargerVoltageToVolts(integerValue(master, QStringLiteral("VOLTAGE_NOW"), -1));
    }

    const double inputPower = inputVoltage * inputCurrent;

    QString healthUi = value(battery, QStringLiteral("HEALTH"), QStringLiteral("—"));
    if (healthUi == QStringLiteral("Good")) healthUi = tr("Good");
    else if (healthUi == QStringLiteral("Overheat")) healthUi = tr("Overheat");
    else if (healthUi == QStringLiteral("Dead")) healthUi = tr("Dead");
    else if (healthUi == QStringLiteral("Over voltage")) healthUi = tr("Over voltage");
    else if (healthUi == QStringLiteral("Unspecified failure")) healthUi = tr("Unspecified failure");
    else if (healthUi == QStringLiteral("Cold")) healthUi = tr("Cold");

    s.insert(QStringLiteral("capacity"), capacity >= 0 ? QStringLiteral("%1 %").arg(capacity) : QStringLiteral("—"));
    s.insert(QStringLiteral("capacityNumber"), capacity);
    s.insert(QStringLiteral("status"), statusUi);
    s.insert(QStringLiteral("rawStatus"), rawStatus);
    s.insert(QStringLiteral("current"), fmtCurrent(current));
    s.insert(QStringLiteral("averageCurrent"), fmtCurrent(currentAvg));
    s.insert(QStringLiteral("voltage"), fmtVoltage(voltage));
    s.insert(QStringLiteral("power"), fmtPower(power));
    s.insert(QStringLiteral("temperature"), fmtTemperature(temp));
    s.insert(QStringLiteral("health"), healthUi);
    s.insert(QStringLiteral("technology"), value(battery, QStringLiteral("TECHNOLOGY"), QStringLiteral("—")));
    s.insert(QStringLiteral("cycles"), integerValue(battery, QStringLiteral("CYCLE_COUNT"), -1) >= 0 ? QString::number(integerValue(battery, QStringLiteral("CYCLE_COUNT"), -1)) : UNAVAILABLE);
    s.insert(QStringLiteral("charge"), counterMah >= 0.0 ? QStringLiteral("%1 mAh").arg(fmt(counterMah, 0)) : QStringLiteral("—"));
    s.insert(QStringLiteral("full"), fullMah >= 0.0 ? QStringLiteral("%1 mAh").arg(fmt(fullMah, 0)) : QStringLiteral("—"));
    s.insert(QStringLiteral("design"), designMah >= 0.0 ? QStringLiteral("%1 mAh").arg(fmt(designMah, 0)) : QStringLiteral("—"));
    s.insert(QStringLiteral("condition"), qIsFinite(condition) ? QStringLiteral("%1 %").arg(fmt(condition, 0)) : QStringLiteral("—"));
    s.insert(QStringLiteral("publishedCapacity"), QStringLiteral("%1 mAh").arg(fmt(JOLLA_PUBLISHED_BATTERY_CAPACITY_MAH, 0)));
    s.insert(QStringLiteral("fullCapacityMismatch"), fullCapacityMismatch);
    s.insert(QStringLiteral("designCapacityMismatch"), designCapacityMismatch);
    s.insert(QStringLiteral("capacitySpecMismatch"), fullCapacityMismatch || designCapacityMismatch);

    s.insert(QStringLiteral("sourceConnected"), sourceKnown ? (sourceConnected ? tr("Yes") : tr("No")) : UNAVAILABLE);
    s.insert(QStringLiteral("chargingMode"), chargingModeUi);
    s.insert(QStringLiteral("usbType"), usbType);
    s.insert(QStringLiteral("activePath"), activePath);
    s.insert(QStringLiteral("inputVoltage"), fmtVoltage(inputVoltage));
    s.insert(QStringLiteral("inputCurrent"), fmtCurrent(inputCurrent));
    s.insert(QStringLiteral("inputPower"), fmtPower(inputPower));

    QString coverStatus;
    if (batteryCharging)
        coverStatus = tr("Charging");
    else if (sourceConnected && batteryStatusKnown)
        coverStatus = tr("Connected / not charging");
    else if (rawStatus.compare(QStringLiteral("Discharging"), Qt::CaseInsensitive) == 0)
        coverStatus = tr("Discharging");
    else
        coverStatus = statusUi;

    s.insert(QStringLiteral("coverStatus"), coverStatus);

    m_summary = s;

    // Reports stay English and include only recognized status/type values.
    m_shortReport =
            QStringLiteral("Battery %1, %2\n"
                           "Battery: %3 / %4 / %5\n"
                           "Charging: %6 / %7\n"
                           "Input: %8 / %9 / %10\n"
                           "Temperature: %11")
            .arg(s.value(QStringLiteral("capacity")).toString())
            .arg(safeEnum(rawStatus))
            .arg(s.value(QStringLiteral("voltage")).toString())
            .arg(s.value(QStringLiteral("current")).toString())
            .arg(s.value(QStringLiteral("power")).toString())
            .arg(chargingModeExport)
            .arg(safeEnum(usbType))
            .arg(s.value(QStringLiteral("inputVoltage")).toString())
            .arg(s.value(QStringLiteral("inputCurrent")).toString())
            .arg(s.value(QStringLiteral("inputPower")).toString())
            .arg(s.value(QStringLiteral("temperature")).toString());
}

QString BatteryMonitor::buildRawPowerSupplyDump(bool anonymize) const
{
    const QDir dir(m_powerRoot);
    const QStringList names = dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System, QDir::Name);
    // Strict export allowlist: never share serial numbers, model/manufacturer strings,
    // arbitrary driver fields or unknown supply names. Local technical view remains raw.
    static const QSet<QString> numericKeys = {
        "CAPACITY", "CURRENT_NOW", "CURRENT_AVG", "CURRENT_MAX", "VOLTAGE_NOW",
        "VOLTAGE_AVG", "VOLTAGE_MAX", "VOLTAGE_MIN", "VOLTAGE_MAX_DESIGN",
        "VOLTAGE_MIN_DESIGN", "TEMP", "CHARGE_COUNTER", "CHARGE_FULL",
        "CHARGE_FULL_DESIGN", "CYCLE_COUNT", "ONLINE", "PRESENT",
        "INPUT_CURRENT_LIMIT", "INPUT_VOLTAGE_LIMIT", "CONSTANT_CHARGE_CURRENT",
        "CONSTANT_CHARGE_CURRENT_MAX", "CONSTANT_CHARGE_VOLTAGE",
        "CONSTANT_CHARGE_VOLTAGE_MAX", "POWER_NOW", "POWER_AVG", "ENERGY_NOW",
        "ENERGY_FULL", "ENERGY_FULL_DESIGN", "CHARGE_NOW", "TIME_TO_EMPTY_NOW",
        "TIME_TO_FULL_NOW"
    };
    static const QSet<QString> enumKeys = {"STATUS", "HEALTH", "TECHNOLOGY", "TYPE", "USB_TYPE"};
    static const QSet<QString> knownNames = {"battery", "primary_chg", "primary_dvchg",
        "mtk-master-charger", "usb", "ac", "wireless"};
    const QRegularExpression integer(QStringLiteral("^[+-]?[0-9]{1,20}$"));
    QStringList out;
    int count = 0;
    for (const QString &name : names) {
        if (++count > 64) { out << QStringLiteral("[additional supplies omitted]"); break; }
        const QString uevent = m_rawUevents.contains(name) ? m_rawUevents.value(name)
                : readTextFile(m_powerRoot + QLatin1Char('/') + name + QStringLiteral("/uevent"));
        if (uevent.isEmpty())
            continue;
        out << QStringLiteral("===== %1 =====").arg(!anonymize || knownNames.contains(name)
                ? name : QStringLiteral("Supply %1").arg(count));
        if (!anonymize) {
            out << uevent;
        } else {
            bool omitted = false;
            const QStringList lines = uevent.split(QLatin1Char('\n'), QString::SkipEmptyParts);
            for (const QString &line : lines) {
                if (!line.startsWith(QStringLiteral("POWER_SUPPLY_"))) { omitted = true; continue; }
                const int pos = line.indexOf(QLatin1Char('='));
                if (pos < 13) { omitted = true; continue; }
                const QString key = line.mid(13, pos - 13);
                QString v = line.mid(pos + 1);
                if (key == QStringLiteral("USB_TYPE")) {
                    SupplyData usb;
                    usb.insert(key, v);
                    v = selectedUsbType(usb);
                }
                if ((numericKeys.contains(key) && integer.match(v).hasMatch())
                        || (enumKeys.contains(key) && safeEnum(v) != UNAVAILABLE))
                    out << QStringLiteral("POWER_SUPPLY_%1=%2").arg(key, v);
                else
                    omitted = true;
            }
            if (omitted) out << QStringLiteral("[other fields omitted for privacy]");
        }
        out << QString();
    }
    return out.join(QLatin1Char('\n')).trimmed();
}

QString BatteryMonitor::technicalSnapshot()
{
    refresh();
    return buildRawPowerSupplyDump(false);
}

QString BatteryMonitor::diagnosticReport()
{
    refresh();
    return QStringLiteral("FelisBattery %1\n"
                          "JP2026 charger diagnostics: %2\n\n"
                          "%3\n\n"
                          "%4")
            .arg(appVersion(),
                 m_jp2026Diagnostics ? QStringLiteral("available") : QStringLiteral("unsupported / incomplete"),
                 m_shortReport,
                 buildRawPowerSupplyDump(true));
}

void BatteryMonitor::refresh()
{
    m_rawUevents.clear();
    const SupplyData battery = readUevent(QStringLiteral("battery"));
    const SupplyData primary = readUevent(QStringLiteral("primary_chg"));
    const SupplyData direct = readUevent(QStringLiteral("primary_dvchg"));
    const SupplyData master = readUevent(QStringLiteral("mtk-master-charger"));

    m_jp2026Diagnostics = !battery.isEmpty() && !primary.isEmpty() && !direct.isEmpty() && !master.isEmpty();
    buildSummary(battery, primary, direct, master);
    m_updatedText = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    emit dataChanged();
}
