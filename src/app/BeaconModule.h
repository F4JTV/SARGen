// SPDX-License-Identifier: GPL-3.0-or-later
// 121.5 MHz-style homing beacon (AM swept tone), continuous transmission.
#pragma once

#include "../dsp/BeaconSweep.h"
#include "TxModule.h"

#include <QVariantList>

#include <memory>

namespace sargen {

class BeaconModule : public TxModule
{
    Q_OBJECT
    Q_PROPERTY(int preset READ preset WRITE setPreset NOTIFY paramsChanged)
    Q_PROPERTY(QStringList presetNames READ presetNames CONSTANT)
    Q_PROPERTY(double startHz READ startHz WRITE setStartHz NOTIFY paramsChanged)
    Q_PROPERTY(double endHz READ endHz WRITE setEndHz NOTIFY paramsChanged)
    Q_PROPERTY(double sweepRateHz READ sweepRateHz WRITE setSweepRateHz NOTIFY paramsChanged)
    Q_PROPERTY(int law READ law WRITE setLaw NOTIFY paramsChanged)
    Q_PROPERTY(double curvature READ curvature WRITE setCurvature NOTIFY paramsChanged)
    Q_PROPERTY(double depth READ depth WRITE setDepth NOTIFY paramsChanged)
    Q_PROPERTY(int autoStopMinutes READ autoStopMinutes WRITE setAutoStopMinutes NOTIFY paramsChanged)
    Q_PROPERTY(QVariantList sweepCurve READ sweepCurve NOTIFY paramsChanged)
    Q_PROPERTY(QVariantList envelopeCurve READ envelopeCurve NOTIFY paramsChanged)
    Q_PROPERTY(QString complianceText READ complianceText NOTIFY paramsChanged)
    Q_PROPERTY(bool compliant READ compliant NOTIFY paramsChanged)

public:
    explicit BeaconModule(HackRfTransmitter *radio, QObject *parent = nullptr);

    int preset() const { return m_preset; }
    void setPreset(int preset);
    QStringList presetNames() const;
    double startHz() const { return m_p.startHz; }
    void setStartHz(double v);
    double endHz() const { return m_p.endHz; }
    void setEndHz(double v);
    double sweepRateHz() const { return m_p.sweepRateHz; }
    void setSweepRateHz(double v);
    int law() const { return static_cast<int>(m_p.law); }
    void setLaw(int v);
    double curvature() const { return m_p.curvature; }
    void setCurvature(double v);
    double depth() const { return m_p.depth; }
    void setDepth(double v);
    int autoStopMinutes() const { return m_autoStopMinutes; }
    void setAutoStopMinutes(int v);
    QVariantList sweepCurve() const;
    QVariantList envelopeCurve() const;
    QString complianceText() const;
    bool compliant() const { return complianceIssues().isEmpty(); }

    Q_INVOKABLE void start();
    Q_INVOKABLE void exportWav(const QUrl &url, double seconds = 10.0);
    Q_INVOKABLE void exportIq(const QUrl &url, double seconds = 5.0);

signals:
    void paramsChanged();

private:
    void changed(bool keepPreset = false);
    void save() const;
    int matchingPreset() const;
    QStringList complianceIssues() const;

    dsp::BeaconParams m_p;
    int m_preset = 0;
    int m_autoStopMinutes = 0;
    std::shared_ptr<dsp::BeaconAmSource> m_source;
};

} // namespace sargen
