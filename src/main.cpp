// SPDX-License-Identifier: GPL-3.0-or-later
// SARGen - Search and rescue exercise signal generator for HackRF.
#include "app/BeaconModule.h"
#include "app/EpirbModule.h"
#include "app/PlotItem.h"
#include "app/PocsagModule.h"
#include "app/UiSettings.h"
#include "hackrf/HackRfTransmitter.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QtQml>
#include <QtQml/qqmlextensionplugin.h>

// The QML user interface is a static QML module linked into the executable.
Q_IMPORT_QML_PLUGIN(SARGenUiPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("SARGen"));
    QGuiApplication::setApplicationName(QStringLiteral("SARGen"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("SARGen"));
    QGuiApplication::setApplicationVersion(QStringLiteral(SARGEN_VERSION));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/sargen.png")));

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        QQuickStyle::setStyle(QStringLiteral("Fusion"));

    sargen::HackRfTransmitter radio;
    sargen::BeaconModule beacon(&radio);
    sargen::PocsagModule pocsag(&radio);
    sargen::EpirbModule epirb(&radio);
    sargen::UiSettings ui;

    const char *uri = "SARGen.Backend";
    qmlRegisterSingletonInstance(uri, 1, 0, "Radio", &radio);
    qmlRegisterSingletonInstance(uri, 1, 0, "Beacon", &beacon);
    qmlRegisterSingletonInstance(uri, 1, 0, "Pocsag", &pocsag);
    qmlRegisterSingletonInstance(uri, 1, 0, "Epirb", &epirb);
    qmlRegisterSingletonInstance(uri, 1, 0, "Ui", &ui);
    qmlRegisterType<sargen::PlotItem>(uri, 1, 0, "Plot");

    QQmlApplicationEngine engine;
    // Same resource prefix on Qt 6.4 (Ubuntu 24.04) and Qt 6.5+.
    engine.addImportPath(QStringLiteral("qrc:/qt/qml"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/SARGenUi/Main.qml")));

    radio.detect();
    return app.exec();
}
