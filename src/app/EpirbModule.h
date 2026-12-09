// SPDX-License-Identifier: GPL-3.0-or-later
// Cospas-Sarsat 406 MHz first-generation beacon burst generator.
#pragma once

#include "../dsp/Cospas406.h"
#include "TxModule.h"

#include <QVariantList>

namespace sargen {

class EpirbModule : public TxModule
{
    Q_OBJECT
    Q_PROPERTY(QString latitudeText READ latitudeText WRITE setLatitudeText NOTIFY paramsChanged)
    Q_PROPERTY(QString longitudeText READ longitudeText WRITE setLongitudeText NOTIFY paramsChanged)
    Q_PROPERTY(bool latitudeValid READ latitudeValid NOTIFY paramsChanged)
    Q_PROPERTY(bool longitudeValid READ longitudeValid NOTIFY paramsChanged)
    Q_PROPERTY(int countryCode READ countryCode WRITE setCountryCode NOTIFY paramsChanged)
    Q_PROPERTY(QString countryName READ countryName NOTIFY paramsChanged)
    Q_PROPERTY(int protocolIndex READ protocolIndex WRITE setProtocolIndex NOTIFY paramsChanged)
    Q_PROPERTY(QStringList protocolNames READ protocolNames CONSTANT)
    Q_PROPERTY(QString identKind READ identKind NOTIFY paramsChanged)
    Q_PROPERTY(QString mmsi READ mmsi WRITE setMmsi NOTIFY paramsChanged)
    Q_PROPERTY(int beaconNumber READ beaconNumber WRITE setBeaconNumber NOTIFY paramsChanged)
    Q_PROPERTY(int typeApproval READ typeApproval WRITE setTypeApproval NOTIFY paramsChanged)
    Q_PROPERTY(int serialNumber READ serialNumber WRITE setSerialNumber NOTIFY paramsChanged)
    Q_PROPERTY(QString hexIdent READ hexIdent WRITE setHexIdent NOTIFY paramsChanged)
    Q_PROPERTY(bool selfTest READ selfTest WRITE setSelfTest NOTIFY paramsChanged)
    Q_PROPERTY(bool homing121 READ homing121 WRITE setHoming121 NOTIFY paramsChanged)
    Q_PROPERTY(bool internalPosition READ internalPosition WRITE setInternalPosition NOTIFY paramsChanged)
    Q_PROPERTY(int modulation READ modulation WRITE setModulation NOTIFY paramsChanged)
    Q_PROPERTY(double fmDeviationHz READ fmDeviationHz WRITE setFmDeviationHz NOTIFY paramsChanged)
    Q_PROPERTY(double intervalSec READ intervalSec WRITE setIntervalSec NOTIFY paramsChanged)
    Q_PROPERTY(bool randomize READ randomize WRITE setRandomize NOTIFY paramsChanged)
    Q_PROPERTY(int burstCount READ burstCount WRITE setBurstCount NOTIFY paramsChanged)
    // Frame
    Q_PROPERTY(bool frameValid READ frameValid NOTIFY frameChanged)
    Q_PROPERTY(QString frameHex READ frameHex NOTIFY frameChanged)
    Q_PROPERTY(QVariantList fields READ fields NOTIFY frameChanged)
    Q_PROPERTY(QString encodedPosition READ encodedPosition NOTIFY frameChanged)
    Q_PROPERTY(double positionErrorM READ positionErrorM NOTIFY frameChanged)
    Q_PROPERTY(QVariantList basebandCurve READ basebandCurve NOTIFY frameChanged)

public:
    explicit EpirbModule(HackRfTransmitter *radio, QObject *parent = nullptr);

    QString latitudeText() const { return m_latText; }
    void setLatitudeText(const QString &v);
    QString longitudeText() const { return m_lonText; }
    void setLongitudeText(const QString &v);
    bool latitudeValid() const { return m_latValid; }
    bool longitudeValid() const { return m_lonValid; }
    int countryCode() const { return m_p.countryCode; }
    void setCountryCode(int v);
    QString countryName() const;
    int protocolIndex() const;
    void setProtocolIndex(int v);
    QStringList protocolNames() const;
    QString identKind() const;
    QString mmsi() const { return QString::number(m_p.mmsi); }
    void setMmsi(const QString &v);
    int beaconNumber() const { return m_p.beaconNumber; }
    void setBeaconNumber(int v);
    int typeApproval() const { return m_p.typeApproval; }
    void setTypeApproval(int v);
    int serialNumber() const { return m_p.serialNumber; }
    void setSerialNumber(int v);
    QString hexIdent() const;
    void setHexIdent(const QString &v);
    bool selfTest() const { return m_p.selfTest; }
    void setSelfTest(bool v);
    bool homing121() const { return m_p.homing121; }
    void setHoming121(bool v);
    bool internalPosition() const { return m_p.internalPosition; }
    void setInternalPosition(bool v);
    int modulation() const { return static_cast<int>(m_mod.mode); }
    void setModulation(int v);
    double fmDeviationHz() const { return m_mod.fmDeviationHz; }
    void setFmDeviationHz(double v);
    double intervalSec() const { return m_intervalSec; }
    void setIntervalSec(double v);
    bool randomize() const { return m_randomize; }
    void setRandomize(bool v);
    int burstCount() const { return m_burstCount; }
    void setBurstCount(int v);

    bool frameValid() const { return m_frameValid; }
    QString frameHex() const { return QString::fromStdString(m_frame.hexMessage); }
    QVariantList fields() const { return m_fields; }
    QString encodedPosition() const;
    double positionErrorM() const { return m_frame.positionErrorMeters; }
    QVariantList basebandCurve() const;

    Q_INVOKABLE void sendOnce();
    Q_INVOKABLE void startRepeating();
    Q_INVOKABLE void exportWav(const QUrl &url);
    Q_INVOKABLE void exportIq(const QUrl &url);
    Q_INVOKABLE QString formatLatitude(double v) const;
    Q_INVOKABLE QString formatLongitude(double v) const;

signals:
    void paramsChanged();
    void frameChanged();

private:
    void rebuild();
    void save() const;
    void transmit(int count);
    void touched();

    dsp::Beacon406Params m_p;
    dsp::Modulation406Params m_mod;
    QString m_latText;
    QString m_lonText;
    bool m_latValid = false;
    bool m_lonValid = false;
    double m_intervalSec = 50.0;
    bool m_randomize = true;
    int m_burstCount = 0;
    dsp::Frame406 m_frame;
    bool m_frameValid = false;
    QVariantList m_fields;
};

} // namespace sargen
