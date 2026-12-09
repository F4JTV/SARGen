// SPDX-License-Identifier: GPL-3.0-or-later
// POCSAG pager message generator.
#pragma once

#include "../dsp/Pocsag.h"
#include "TxModule.h"

#include <QVariantList>

namespace sargen {

class PocsagModule : public TxModule
{
    Q_OBJECT
    Q_PROPERTY(int address READ address WRITE setAddress NOTIFY paramsChanged)
    Q_PROPERTY(int functionBits READ functionBits WRITE setFunctionBits NOTIFY paramsChanged)
    Q_PROPERTY(int messageType READ messageType WRITE setMessageType NOTIFY paramsChanged)
    Q_PROPERTY(QString message READ message WRITE setMessage NOTIFY paramsChanged)
    Q_PROPERTY(int baud READ baud WRITE setBaud NOTIFY paramsChanged)
    Q_PROPERTY(double deviationHz READ deviationHz WRITE setDeviationHz NOTIFY paramsChanged)
    Q_PROPERTY(bool invert READ invert WRITE setInvert NOTIFY paramsChanged)
    Q_PROPERTY(int charset READ charset WRITE setCharset NOTIFY paramsChanged)
    Q_PROPERTY(int repeatCount READ repeatCount WRITE setRepeatCount NOTIFY paramsChanged)
    Q_PROPERTY(double repeatInterval READ repeatInterval WRITE setRepeatInterval NOTIFY paramsChanged)
    // Encoding result
    Q_PROPERTY(bool encodedOk READ encodedOk NOTIFY encodedChanged)
    Q_PROPERTY(QString encodeError READ encodeError NOTIFY encodedChanged)
    Q_PROPERTY(QString pagerText READ pagerText NOTIFY encodedChanged)
    Q_PROPERTY(int batches READ batches NOTIFY encodedChanged)
    Q_PROPERTY(int codewordCount READ codewordCount NOTIFY encodedChanged)
    Q_PROPERTY(double durationSec READ durationSec NOTIFY encodedChanged)
    Q_PROPERTY(QVariantList codewords READ codewords NOTIFY encodedChanged)

public:
    explicit PocsagModule(HackRfTransmitter *radio, QObject *parent = nullptr);

    int address() const { return static_cast<int>(m_p.address); }
    void setAddress(int v);
    int functionBits() const { return m_p.function; }
    void setFunctionBits(int v);
    int messageType() const { return static_cast<int>(m_p.type); }
    void setMessageType(int v);
    QString message() const { return m_message; }
    void setMessage(const QString &v);
    int baud() const { return m_p.baud; }
    void setBaud(int v);
    double deviationHz() const { return m_deviationHz; }
    void setDeviationHz(double v);
    bool invert() const { return m_invert; }
    void setInvert(bool v);
    int charset() const { return m_charset; }
    void setCharset(int v);
    int repeatCount() const { return m_repeatCount; }
    void setRepeatCount(int v);
    double repeatInterval() const { return m_repeatInterval; }
    void setRepeatInterval(double v);

    bool encodedOk() const { return m_enc.ok; }
    QString encodeError() const { return QString::fromStdString(m_enc.error); }
    QString pagerText() const { return m_pagerText; }
    int batches() const { return m_enc.batches; }
    int codewordCount() const { return static_cast<int>(m_enc.codewords.size()); }
    double durationSec() const { return dsp::pocsagDuration(m_enc.bits.size(), m_p.baud); }
    QVariantList codewords() const { return m_codewords; }

    Q_INVOKABLE void send();
    Q_INVOKABLE void exportWav(const QUrl &url);
    Q_INVOKABLE void exportIq(const QUrl &url);

    // Converts user text to what the pager will receive (7-bit, optional
    // French ISO 646 national variant for accented letters).
    static QString toPagerText(const QString &text, int charset, bool numeric);

signals:
    void paramsChanged();
    void encodedChanged();

private:
    void reencode();
    void save() const;

    dsp::PocsagParams m_p;
    QString m_message;
    QString m_pagerText;
    double m_deviationHz = 4500.0;
    bool m_invert = false;
    int m_charset = 0;
    int m_repeatCount = 1;
    double m_repeatInterval = 5.0;
    dsp::PocsagEncoded m_enc;
    QVariantList m_codewords;
};

} // namespace sargen
