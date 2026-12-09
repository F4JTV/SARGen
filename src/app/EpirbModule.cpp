// SPDX-License-Identifier: GPL-3.0-or-later
#include "EpirbModule.h"

#include <QPointF>

#include <algorithm>
#include <memory>

namespace sargen {

namespace {

const dsp::Protocol406 kProtocols[] = {
    dsp::Protocol406::EpirbMmsi,     dsp::Protocol406::EpirbSerial,
    dsp::Protocol406::PlbSerial,     dsp::Protocol406::EltSerial,
    dsp::Protocol406::EltAircraftAddress, dsp::Protocol406::ShipSecurity,
    dsp::Protocol406::StandardTest,
};
constexpr int kProtocolCount = static_cast<int>(sizeof kProtocols / sizeof kProtocols[0]);

struct Mid {
    int code;
    const char *country;
};
// Maritime Identification Digits (ITU) commonly met in European exercises.
const Mid kMids[] = {
    {201, "Albania"}, {203, "Austria"}, {205, "Belgium"}, {209, "Cyprus"}, {210, "Cyprus"},
    {211, "Germany"}, {212, "Cyprus"}, {218, "Germany"}, {219, "Denmark"}, {220, "Denmark"},
    {224, "Spain"}, {225, "Spain"}, {226, "France"}, {227, "France"}, {228, "France"},
    {230, "Finland"}, {232, "United Kingdom"}, {233, "United Kingdom"}, {234, "United Kingdom"},
    {235, "United Kingdom"}, {237, "Greece"}, {238, "Croatia"}, {239, "Greece"}, {240, "Greece"},
    {241, "Greece"}, {244, "Netherlands"}, {245, "Netherlands"}, {246, "Netherlands"},
    {247, "Italy"}, {248, "Malta"}, {249, "Malta"}, {250, "Ireland"}, {251, "Iceland"},
    {253, "Luxembourg"}, {254, "Monaco"}, {255, "Portugal (Madeira)"}, {257, "Norway"},
    {258, "Norway"}, {259, "Norway"}, {261, "Poland"}, {263, "Portugal"}, {265, "Sweden"},
    {266, "Sweden"}, {269, "Switzerland"}, {316, "Canada"}, {338, "USA"}, {366, "USA"},
    {367, "USA"}, {368, "USA"}, {369, "USA"}, {503, "Australia"}, {512, "New Zealand"},
};

QString fieldGroup(int first)
{
    if (first < 24)
        return QStringLiteral("sync");
    if (first >= 85 && first < 106)
        return QStringLiteral("bch");
    if (first >= 132)
        return QStringLiteral("bch");
    if (first >= 106)
        return QStringLiteral("pdf2");
    return QStringLiteral("pdf1");
}
} // namespace

EpirbModule::EpirbModule(HackRfTransmitter *radio, QObject *parent)
    : TxModule(QStringLiteral("epirb"), 433.025e6, 40, true, radio, parent)
{
    m_latText = loadValue(QStringLiteral("latitude"), QStringLiteral("43°45'12.5\"N")).toString();
    m_lonText = loadValue(QStringLiteral("longitude"), QStringLiteral("7°25'30.2\"E")).toString();
    m_p.countryCode = loadValue(QStringLiteral("countryCode"), 227).toInt();
    const int proto = loadValue(QStringLiteral("protocol"), static_cast<int>(dsp::Protocol406::EpirbSerial)).toInt();
    m_p.protocol = dsp::Protocol406::EpirbSerial;
    for (dsp::Protocol406 p : kProtocols)
        if (static_cast<int>(p) == proto)
            m_p.protocol = p;
    m_p.mmsi = loadValue(QStringLiteral("mmsi"), 227000000u).toUInt();
    m_p.beaconNumber = loadValue(QStringLiteral("beaconNumber"), 0).toInt();
    m_p.typeApproval = loadValue(QStringLiteral("typeApproval"), 123).toInt();
    m_p.serialNumber = loadValue(QStringLiteral("serialNumber"), 4567).toInt();
    m_p.aircraftAddress = loadValue(QStringLiteral("aircraftAddress"), 0x3A1234u).toUInt();
    m_p.testData = loadValue(QStringLiteral("testData"), 0u).toUInt();
    m_p.selfTest = loadValue(QStringLiteral("selfTest"), false).toBool();
    m_p.homing121 = loadValue(QStringLiteral("homing121"), true).toBool();
    m_p.internalPosition = loadValue(QStringLiteral("internalPosition"), true).toBool();
    m_mod.mode = static_cast<dsp::Modulation406>(loadValue(QStringLiteral("modulation"), 0).toInt() == 1 ? 1 : 0);
    m_mod.fmDeviationHz = loadValue(QStringLiteral("fmDeviationHz"), 2000.0).toDouble();
    m_intervalSec = loadValue(QStringLiteral("intervalSec"), 50.0).toDouble();
    m_randomize = loadValue(QStringLiteral("randomize"), true).toBool();
    m_burstCount = loadValue(QStringLiteral("burstCount"), 0).toInt();
    rebuild();
}

void EpirbModule::save() const
{
    saveValue(QStringLiteral("latitude"), m_latText);
    saveValue(QStringLiteral("longitude"), m_lonText);
    saveValue(QStringLiteral("countryCode"), m_p.countryCode);
    saveValue(QStringLiteral("protocol"), static_cast<int>(m_p.protocol));
    saveValue(QStringLiteral("mmsi"), m_p.mmsi);
    saveValue(QStringLiteral("beaconNumber"), m_p.beaconNumber);
    saveValue(QStringLiteral("typeApproval"), m_p.typeApproval);
    saveValue(QStringLiteral("serialNumber"), m_p.serialNumber);
    saveValue(QStringLiteral("aircraftAddress"), m_p.aircraftAddress);
    saveValue(QStringLiteral("testData"), m_p.testData);
    saveValue(QStringLiteral("selfTest"), m_p.selfTest);
    saveValue(QStringLiteral("homing121"), m_p.homing121);
    saveValue(QStringLiteral("internalPosition"), m_p.internalPosition);
    saveValue(QStringLiteral("modulation"), static_cast<int>(m_mod.mode));
    saveValue(QStringLiteral("fmDeviationHz"), m_mod.fmDeviationHz);
    saveValue(QStringLiteral("intervalSec"), m_intervalSec);
    saveValue(QStringLiteral("randomize"), m_randomize);
    saveValue(QStringLiteral("burstCount"), m_burstCount);
}

void EpirbModule::touched()
{
    save();
    rebuild();
    emit paramsChanged();
}

void EpirbModule::rebuild()
{
    double lat = 0.0, lon = 0.0;
    m_latValid = dsp::parseCoordinate(m_latText.toStdString(), "NS", lat);
    m_lonValid = dsp::parseCoordinate(m_lonText.toStdString(), "EW", lon);
    if (m_latValid)
        m_p.latitude = lat;
    if (m_lonValid)
        m_p.longitude = lon;

    m_frame = dsp::build406Frame(m_p);
    m_frameValid = m_latValid && m_lonValid && m_frame.bchOk;

    m_fields.clear();
    for (const dsp::Field406 &f : m_frame.fields) {
        QString bits;
        for (int i = 0; i < f.length; ++i)
            bits += m_frame.bits[static_cast<size_t>(f.first + i)] ? QLatin1Char('1') : QLatin1Char('0');
        QVariantMap m;
        m.insert(QStringLiteral("name"), QString::fromLatin1(f.name));
        m.insert(QStringLiteral("first"), f.first + 1); // 1-based, as in C/S T.001
        m.insert(QStringLiteral("last"), f.first + f.length);
        m.insert(QStringLiteral("bits"), bits);
        m.insert(QStringLiteral("value"), QString::fromStdString(f.value));
        m.insert(QStringLiteral("group"), fieldGroup(f.first));
        m_fields << m;
    }
    emit frameChanged();
}

void EpirbModule::setLatitudeText(const QString &v)
{
    if (v == m_latText)
        return;
    m_latText = v;
    touched();
}

void EpirbModule::setLongitudeText(const QString &v)
{
    if (v == m_lonText)
        return;
    m_lonText = v;
    touched();
}

void EpirbModule::setCountryCode(int v)
{
    v = std::clamp(v, 0, 999);
    if (v == m_p.countryCode)
        return;
    m_p.countryCode = v;
    touched();
}

QString EpirbModule::countryName() const
{
    for (const Mid &m : kMids)
        if (m.code == m_p.countryCode)
            return QString::fromLatin1(m.country);
    return tr("Unknown MID");
}

int EpirbModule::protocolIndex() const
{
    for (int i = 0; i < kProtocolCount; ++i)
        if (kProtocols[i] == m_p.protocol)
            return i;
    return 0;
}

void EpirbModule::setProtocolIndex(int v)
{
    if (v < 0 || v >= kProtocolCount || kProtocols[v] == m_p.protocol)
        return;
    m_p.protocol = kProtocols[v];
    touched();
}

QStringList EpirbModule::protocolNames() const
{
    QStringList out;
    for (dsp::Protocol406 p : kProtocols) {
        const int code = static_cast<int>(p);
        out << QStringLiteral("%1  (%2)")
                   .arg(QString::fromLatin1(dsp::protocol406Name(p)))
                   .arg(code, 4, 2, QLatin1Char('0'));
    }
    return out;
}

QString EpirbModule::identKind() const
{
    switch (m_p.protocol) {
    case dsp::Protocol406::EpirbMmsi:
        return QStringLiteral("mmsiBeacon");
    case dsp::Protocol406::ShipSecurity:
        return QStringLiteral("mmsi");
    case dsp::Protocol406::EltAircraftAddress:
        return QStringLiteral("address");
    case dsp::Protocol406::StandardTest:
        return QStringLiteral("test");
    default:
        return QStringLiteral("serial");
    }
}

void EpirbModule::setMmsi(const QString &v)
{
    bool ok = false;
    const uint value = v.trimmed().toUInt(&ok);
    if (!ok || value > 999999999u || value == m_p.mmsi)
        return;
    m_p.mmsi = value;
    touched();
}

void EpirbModule::setBeaconNumber(int v)
{
    v = std::clamp(v, 0, 15);
    if (v == m_p.beaconNumber)
        return;
    m_p.beaconNumber = v;
    touched();
}

void EpirbModule::setTypeApproval(int v)
{
    v = std::clamp(v, 0, 1023);
    if (v == m_p.typeApproval)
        return;
    m_p.typeApproval = v;
    touched();
}

void EpirbModule::setSerialNumber(int v)
{
    v = std::clamp(v, 0, 16383);
    if (v == m_p.serialNumber)
        return;
    m_p.serialNumber = v;
    touched();
}

QString EpirbModule::hexIdent() const
{
    const uint32_t v = m_p.protocol == dsp::Protocol406::EltAircraftAddress ? m_p.aircraftAddress : m_p.testData;
    return QStringLiteral("%1").arg(v, 6, 16, QLatin1Char('0')).toUpper();
}

void EpirbModule::setHexIdent(const QString &v)
{
    bool ok = false;
    const uint value = v.trimmed().toUInt(&ok, 16);
    if (!ok || value > 0xFFFFFFu)
        return;
    uint32_t &target = m_p.protocol == dsp::Protocol406::EltAircraftAddress ? m_p.aircraftAddress : m_p.testData;
    if (target == value)
        return;
    target = value;
    touched();
}

void EpirbModule::setSelfTest(bool v)
{
    if (v == m_p.selfTest)
        return;
    m_p.selfTest = v;
    touched();
}

void EpirbModule::setHoming121(bool v)
{
    if (v == m_p.homing121)
        return;
    m_p.homing121 = v;
    touched();
}

void EpirbModule::setInternalPosition(bool v)
{
    if (v == m_p.internalPosition)
        return;
    m_p.internalPosition = v;
    touched();
}

void EpirbModule::setModulation(int v)
{
    const auto mode = v == 1 ? dsp::Modulation406::PmStandard : dsp::Modulation406::FmBiphase;
    if (mode == m_mod.mode)
        return;
    m_mod.mode = mode;
    save();
    emit paramsChanged();
}

void EpirbModule::setFmDeviationHz(double v)
{
    v = std::clamp(v, 100.0, 10000.0);
    if (qFuzzyCompare(v, m_mod.fmDeviationHz))
        return;
    m_mod.fmDeviationHz = v;
    save();
    emit paramsChanged();
}

void EpirbModule::setIntervalSec(double v)
{
    v = std::clamp(v, 2.0, 3600.0);
    if (qFuzzyCompare(v, m_intervalSec))
        return;
    m_intervalSec = v;
    save();
    emit paramsChanged();
}

void EpirbModule::setRandomize(bool v)
{
    if (v == m_randomize)
        return;
    m_randomize = v;
    save();
    emit paramsChanged();
}

void EpirbModule::setBurstCount(int v)
{
    v = std::clamp(v, 0, 10000);
    if (v == m_burstCount)
        return;
    m_burstCount = v;
    save();
    emit paramsChanged();
}

QString EpirbModule::encodedPosition() const
{
    return QStringLiteral("%1  %2")
        .arg(QString::fromStdString(dsp::formatDms(m_frame.encodedLatitude, true)),
             QString::fromStdString(dsp::formatDms(m_frame.encodedLongitude, false)));
}

QString EpirbModule::formatLatitude(double v) const
{
    return QString::fromStdString(dsp::formatDms(v, true));
}

QString EpirbModule::formatLongitude(double v) const
{
    return QString::fromStdString(dsp::formatDms(v, false));
}

QVariantList EpirbModule::basebandCurve() const
{
    // Step plot of the Biphase-L baseband: x in ms, y in -1..+1.
    QVariantList pts;
    const double carrierMs = m_mod.carrierSec * 1000.0;
    const double halfMs = 1000.0 / 400.0 / 2.0;
    pts << QPointF(0.0, 0.0) << QPointF(carrierMs, 0.0);
    double t = carrierMs;
    double prev = 0.0;
    for (uint8_t b : m_frame.bits) {
        const double first = b ? 1.0 : -1.0;
        for (double level : {first, -first}) {
            if (level != prev) {
                pts << QPointF(t, prev) << QPointF(t, level);
                prev = level;
            }
            t += halfMs;
        }
    }
    pts << QPointF(t, prev);
    return pts;
}

void EpirbModule::transmit(int count)
{
    if (active())
        return;
    if (!m_frameValid) {
        report(tr("406: the frame is not valid (check the position)"), true);
        return;
    }
    TxRequest r;
    r.label = m_mod.mode == dsp::Modulation406::PmStandard ? tr("406 PM") : tr("406 FM");
    r.burst = std::make_shared<const dsp::IqBuffer>(dsp::burst406Iq(m_frame, sampleRate(), m_mod));
    r.burstCount = count;
    r.intervalSec = m_intervalSec;
    r.jitterSec = m_randomize ? m_intervalSec * 0.05 : 0.0; // C/S T.001: 50 s +/- 2.5 s
    launch(r);
}

void EpirbModule::sendOnce()
{
    transmit(1);
}

void EpirbModule::startRepeating()
{
    transmit(m_burstCount);
}

void EpirbModule::exportWav(const QUrl &url)
{
    if (!m_frameValid) {
        report(tr("406: the frame is not valid (check the position)"), true);
        return;
    }
    const auto audio = dsp::burst406Audio(m_frame, 48000, 3, 0.5);
    const auto bytes = dsp::encodeWav16(audio, 48000);
    saveBytes(url, bytes.data(), static_cast<qint64>(bytes.size()), tr("406 Biphase-L audio (WAV 48 kHz, 3 bursts)"));
}

void EpirbModule::exportIq(const QUrl &url)
{
    if (!m_frameValid) {
        report(tr("406: the frame is not valid (check the position)"), true);
        return;
    }
    const auto iq = dsp::burst406Iq(m_frame, sampleRate(), m_mod);
    saveBytes(url, iq.data(), static_cast<qint64>(iq.size()),
              tr("406 burst IQ (cs8, %1 MS/s)").arg(sampleRate() / 1e6, 0, 'f', 0));
}

} // namespace sargen
