// SPDX-License-Identifier: GPL-3.0-or-later
#include "PocsagModule.h"

#include <QHash>

#include <algorithm>
#include <memory>

namespace sargen {

namespace {
constexpr int kMaxMessageChars = 512;

// ISO 646-FR national variant used by French alphanumeric pagers.
const QHash<QChar, char> &frenchToWire()
{
    static const QHash<QChar, char> map = {
        {QChar(0x00A3), '$'},  // £
        {QChar(0x00E0), '@'},  // à
        {QChar(0x00B0), '['},  // °
        {QChar(0x00E7), '\\'}, // ç
        {QChar(0x00A7), ']'},  // §
        {QChar(0x00B5), '`'},  // µ
        {QChar(0x00E9), '{'},  // é
        {QChar(0x00F9), '|'},  // ù
        {QChar(0x00E8), '}'},  // è
        {QChar(0x00A8), '~'},  // ¨
    };
    return map;
}

// ASCII symbols that the French variant reuses for accented letters.
char frenchSafeSymbol(char c)
{
    switch (c) {
    case '$': return 'S';
    case '@': return 'a';
    case '[': return '(';
    case '\\': return '/';
    case ']': return ')';
    case '`': return '\'';
    case '{': return '(';
    case '|': return '!';
    case '}': return ')';
    case '~': return '-';
    default: return c;
    }
}

QString transliterate(QChar c)
{
    switch (c.unicode()) {
    case 0x2018: case 0x2019: case 0x00B4: return QStringLiteral("'");
    case 0x201C: case 0x201D: case 0x00AB: case 0x00BB: return QStringLiteral("\"");
    case 0x2013: case 0x2014: case 0x2212: return QStringLiteral("-");
    case 0x2026: return QStringLiteral("...");
    case 0x0153: return QStringLiteral("oe");
    case 0x0152: return QStringLiteral("OE");
    case 0x00E6: return QStringLiteral("ae");
    case 0x00C6: return QStringLiteral("AE");
    case 0x00DF: return QStringLiteral("ss");
    case 0x20AC: return QStringLiteral("EUR");
    case 0x00A0: case 0x202F: return QStringLiteral(" ");
    default: break;
    }
    if (c == QLatin1Char('\n') || c == QLatin1Char('\r') || c == QLatin1Char('\t'))
        return QStringLiteral(" ");
    // Strip accents: decompose and keep the base letter.
    const QString d = QString(c).normalized(QString::NormalizationForm_D);
    QString out;
    for (QChar x : d)
        if (x.category() != QChar::Mark_NonSpacing && x.unicode() >= 0x20 && x.unicode() < 0x7F)
            out += x;
    return out.isEmpty() ? QStringLiteral("?") : out;
}
} // namespace

QString PocsagModule::toPagerText(const QString &text, int charset, bool numeric)
{
    QString out;
    if (numeric) {
        for (QChar c : text) {
            if (c == QLatin1Char('\n') || c == QLatin1Char('\r'))
                continue;
            out += c.toUpper();
        }
        return out;
    }
    const bool french = charset == 1;
    for (QChar c : text) {
        if (french) {
            auto it = frenchToWire().constFind(c);
            if (it != frenchToWire().cend()) {
                out += QLatin1Char(it.value());
                continue;
            }
        }
        QString t = (c.unicode() >= 0x20 && c.unicode() < 0x7F) ? QString(c) : transliterate(c);
        if (french)
            for (QChar &x : t)
                x = QLatin1Char(frenchSafeSymbol(x.toLatin1()));
        out += t;
    }
    return out;
}

PocsagModule::PocsagModule(HackRfTransmitter *radio, QObject *parent)
    : TxModule(QStringLiteral("pocsag"), 173.5125e6, 20, false, radio, parent)
{
    m_p.address = static_cast<uint32_t>(loadValue(QStringLiteral("address"), 60540).toUInt());
    m_p.function = loadValue(QStringLiteral("function"), 3).toInt();
    m_p.type = static_cast<dsp::PocsagMessageType>(loadValue(QStringLiteral("type"), 0).toInt());
    m_p.baud = loadValue(QStringLiteral("baud"), 1200).toInt();
    m_message = loadValue(QStringLiteral("message"), QStringLiteral("POCSAG TEST MESSAGE")).toString();
    m_deviationHz = loadValue(QStringLiteral("deviationHz"), 4500.0).toDouble();
    m_invert = loadValue(QStringLiteral("invert"), false).toBool();
    m_charset = loadValue(QStringLiteral("charset"), 0).toInt();
    m_repeatCount = loadValue(QStringLiteral("repeatCount"), 1).toInt();
    m_repeatInterval = loadValue(QStringLiteral("repeatInterval"), 5.0).toDouble();
    reencode();
}

void PocsagModule::save() const
{
    saveValue(QStringLiteral("address"), m_p.address);
    saveValue(QStringLiteral("function"), m_p.function);
    saveValue(QStringLiteral("type"), static_cast<int>(m_p.type));
    saveValue(QStringLiteral("baud"), m_p.baud);
    saveValue(QStringLiteral("message"), m_message);
    saveValue(QStringLiteral("deviationHz"), m_deviationHz);
    saveValue(QStringLiteral("invert"), m_invert);
    saveValue(QStringLiteral("charset"), m_charset);
    saveValue(QStringLiteral("repeatCount"), m_repeatCount);
    saveValue(QStringLiteral("repeatInterval"), m_repeatInterval);
}

void PocsagModule::reencode()
{
    const bool numeric = m_p.type == dsp::PocsagMessageType::Numeric;
    const QString wire = toPagerText(m_message, m_charset, numeric);
    m_p.message = m_p.type == dsp::PocsagMessageType::ToneOnly ? std::string()
                                                                 : wire.toLatin1().toStdString();
    m_enc = dsp::encodePocsag(m_p);

    // What the pager will display
    if (m_p.type == dsp::PocsagMessageType::ToneOnly) {
        m_pagerText.clear();
    } else if (m_charset == 1 && !numeric) {
        m_pagerText.clear();
        for (QChar c : wire) {
            QChar shown = c;
            for (auto it = frenchToWire().cbegin(); it != frenchToWire().cend(); ++it)
                if (QLatin1Char(it.value()) == c)
                    shown = it.key();
            m_pagerText += shown;
        }
    } else {
        m_pagerText = wire;
    }

    m_codewords.clear();
    if (m_enc.ok) {
        const uint32_t addrPrefix = 0u; // address codewords have bit 31 = 0
        for (uint32_t w : m_enc.codewords) {
            QString kind;
            if (w == dsp::kPocsagSync)
                kind = QStringLiteral("sync");
            else if (w == dsp::kPocsagIdle)
                kind = QStringLiteral("idle");
            else if ((w >> 31) == addrPrefix)
                kind = QStringLiteral("address");
            else
                kind = QStringLiteral("message");
            QVariantMap m;
            m.insert(QStringLiteral("hex"), QStringLiteral("%1").arg(w, 8, 16, QLatin1Char('0')).toUpper());
            m.insert(QStringLiteral("kind"), kind);
            m_codewords << m;
        }
    }
    emit encodedChanged();
}

void PocsagModule::setAddress(int v)
{
    v = std::clamp(v, 0, static_cast<int>(dsp::kPocsagMaxAddress));
    if (static_cast<uint32_t>(v) == m_p.address)
        return;
    m_p.address = static_cast<uint32_t>(v);
    save();
    reencode();
    emit paramsChanged();
}

void PocsagModule::setFunctionBits(int v)
{
    v = std::clamp(v, 0, 3);
    if (v == m_p.function)
        return;
    m_p.function = v;
    save();
    reencode();
    emit paramsChanged();
}

void PocsagModule::setMessageType(int v)
{
    v = std::clamp(v, 0, 2);
    if (v == static_cast<int>(m_p.type))
        return;
    m_p.type = static_cast<dsp::PocsagMessageType>(v);
    // Conventional function bits for each message type.
    if (m_p.type == dsp::PocsagMessageType::Alphanumeric)
        m_p.function = 3;
    else if (m_p.type == dsp::PocsagMessageType::Numeric)
        m_p.function = 0;
    save();
    reencode();
    emit paramsChanged();
}

void PocsagModule::setMessage(const QString &v)
{
    const QString t = v.left(kMaxMessageChars);
    if (t == m_message)
        return;
    m_message = t;
    save();
    reencode();
    emit paramsChanged();
}

void PocsagModule::setBaud(int v)
{
    if (v != 512 && v != 1200 && v != 2400)
        v = 1200;
    if (v == m_p.baud)
        return;
    m_p.baud = v;
    save();
    reencode();
    emit paramsChanged();
}

void PocsagModule::setDeviationHz(double v)
{
    v = std::clamp(v, 1000.0, 10000.0);
    if (qFuzzyCompare(v, m_deviationHz))
        return;
    m_deviationHz = v;
    save();
    emit paramsChanged();
}

void PocsagModule::setInvert(bool v)
{
    if (v == m_invert)
        return;
    m_invert = v;
    save();
    emit paramsChanged();
}

void PocsagModule::setCharset(int v)
{
    v = std::clamp(v, 0, 1);
    if (v == m_charset)
        return;
    m_charset = v;
    save();
    reencode();
    emit paramsChanged();
}

void PocsagModule::setRepeatCount(int v)
{
    v = std::clamp(v, 0, 1000);
    if (v == m_repeatCount)
        return;
    m_repeatCount = v;
    save();
    emit paramsChanged();
}

void PocsagModule::setRepeatInterval(double v)
{
    v = std::clamp(v, 1.0, 3600.0);
    if (qFuzzyCompare(v, m_repeatInterval))
        return;
    m_repeatInterval = v;
    save();
    emit paramsChanged();
}

void PocsagModule::send()
{
    if (active())
        return;
    if (!m_enc.ok) {
        report(tr("POCSAG: %1").arg(encodeError()), true);
        return;
    }
    dsp::PocsagModulation mod;
    mod.deviationHz = m_deviationHz;
    mod.invert = m_invert;
    TxRequest r;
    r.label = tr("POCSAG %1 to %2").arg(m_p.baud).arg(m_p.address);
    r.burst = std::make_shared<const dsp::IqBuffer>(dsp::pocsagIq(m_enc.bits, m_p.baud, sampleRate(), mod));
    r.burstCount = m_repeatCount;
    r.intervalSec = m_repeatInterval;
    launch(r);
}

void PocsagModule::exportWav(const QUrl &url)
{
    if (!m_enc.ok) {
        report(tr("POCSAG: %1").arg(encodeError()), true);
        return;
    }
    // 22050 Hz is what multimon-ng expects for raw input.
    const auto audio = dsp::pocsagAudio(m_enc.bits, m_p.baud, 22050, m_invert);
    const auto bytes = dsp::encodeWav16(audio, 22050);
    saveBytes(url, bytes.data(), static_cast<qint64>(bytes.size()), tr("POCSAG discriminator audio (WAV 22.05 kHz)"));
}

void PocsagModule::exportIq(const QUrl &url)
{
    if (!m_enc.ok) {
        report(tr("POCSAG: %1").arg(encodeError()), true);
        return;
    }
    dsp::PocsagModulation mod;
    mod.deviationHz = m_deviationHz;
    mod.invert = m_invert;
    const auto iq = dsp::pocsagIq(m_enc.bits, m_p.baud, sampleRate(), mod);
    saveBytes(url, iq.data(), static_cast<qint64>(iq.size()),
              tr("POCSAG IQ (cs8, %1 MS/s)").arg(sampleRate() / 1e6, 0, 'f', 0));
}

} // namespace sargen
