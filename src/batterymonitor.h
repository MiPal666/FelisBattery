#ifndef BATTERYMONITOR_H
#define BATTERYMONITOR_H

#include <QObject>
#include <QVariantMap>
#include <QMap>
#include <QString>
#include <QTimer>

class BatteryMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY dataChanged)
    Q_PROPERTY(QString shortReport READ shortReport NOTIFY dataChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString updatedText READ updatedText NOTIFY dataChanged)
    Q_PROPERTY(bool jp2026Diagnostics READ jp2026Diagnostics NOTIFY dataChanged)

public:
    explicit BatteryMonitor(QObject *parent = nullptr, const QString &powerRoot = QStringLiteral("/sys/class/power_supply"));

    QVariantMap summary() const { return m_summary; }
    QString shortReport() const { return m_shortReport; }
    QString appVersion() const;
    Q_INVOKABLE QString technicalSnapshot();
    Q_INVOKABLE QString diagnosticReport();
    QString updatedText() const { return m_updatedText; }
    bool jp2026Diagnostics() const { return m_jp2026Diagnostics; }

    Q_INVOKABLE void refresh();

signals:
    void dataChanged();

private:
    typedef QMap<QString, QString> SupplyData;

    static QString readTextFile(const QString &path);
    SupplyData readUevent(const QString &supplyName);
    void updateInterval(Qt::ApplicationState state);
    static qlonglong integerValue(const SupplyData &data, const QString &key, qlonglong fallback = 0);
    static double realValue(const SupplyData &data, const QString &key, double divisor, double fallback);
    static QString value(const SupplyData &data, const QString &key, const QString &fallback = QString());
    static QString selectedUsbType(const SupplyData &data);
    static QString fmt(double number, int decimals);
    static QString fmtCurrent(double amps);
    static QString fmtPower(double watts);
    static QString fmtVoltage(double volts);
    static QString fmtTemperature(double celsius);
    static double chargerVoltageToVolts(qlonglong raw);

    QString buildRawPowerSupplyDump(bool anonymize) const;
    void buildSummary(const SupplyData &battery,
                      const SupplyData &primary,
                      const SupplyData &direct,
                      const SupplyData &master);

    QVariantMap m_summary;
    QString m_shortReport;
    QString m_updatedText;
    bool m_jp2026Diagnostics;
    QTimer m_timer;
    const QString m_powerRoot;
    QMap<QString, QString> m_rawUevents;
};

#endif
