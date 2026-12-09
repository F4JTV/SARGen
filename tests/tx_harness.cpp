// SPDX-License-Identifier: GPL-3.0-or-later
// Drives the real modules and transmitter headless (no GUI), for use with
// the mock libhackrf: tx_harness <pocsag|epirb|beacon|guard> [args]
#include "../src/app/BeaconModule.h"
#include "../src/app/EpirbModule.h"
#include "../src/app/PocsagModule.h"
#include "../src/hackrf/HackRfTransmitter.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QTimer>

#include <cstdio>

using namespace sargen;

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("SARGenTest"));
    QCoreApplication::setApplicationName(QStringLiteral("tx_harness"));
    const QString mode = argc > 1 ? QString::fromLatin1(argv[1]) : QStringLiteral("pocsag");

    HackRfTransmitter radio;
    BeaconModule beacon(&radio);
    PocsagModule pocsag(&radio);
    EpirbModule epirb(&radio);

    QObject::connect(&radio, &HackRfTransmitter::logChanged, [&] {
        std::printf("LOG %s\n", qPrintable(radio.log().constLast()));
        std::fflush(stdout);
    });
    QObject::connect(&radio, &HackRfTransmitter::sessionFinished, [&](const QString &owner, bool ok) {
        std::printf("FINISHED %s ok=%d\n", qPrintable(owner), ok);
        std::fflush(stdout);
        QTimer::singleShot(200, &app, &QCoreApplication::quit);
    });
    QTimer::singleShot(30000, &app, [&] {
        std::printf("TIMEOUT\n");
        app.exit(2);
    });

    radio.detect();
    QTimer::singleShot(300, &app, [&] {
        std::printf("DEVICE %d %s | %s\n", radio.devicePresent(), qPrintable(radio.deviceInfo()),
                    qPrintable(radio.libraryInfo()));
        std::fflush(stdout);
        if (mode == QLatin1String("pocsag")) {
            QElapsedTimer et;
            et.start();
            auto mark = [&](const char *what) { std::printf("T %-14s %lld ms\n", what, static_cast<long long>(et.elapsed())); std::fflush(stdout); };
            pocsag.setFrequencyHz(466.075e6);
            mark("freq");
            pocsag.setAddress(1234567);
            pocsag.setMessageType(0);
            pocsag.setCharset(1);
            mark("before msg");
            pocsag.setMessage(QStringLiteral("Exercice : rendez-vous à l'hélistation, prévoir café"));
            mark("msg");
            pocsag.setRepeatCount(2);
            pocsag.setRepeatInterval(3.0);
            std::printf("PAGER_TEXT %s\n", qPrintable(pocsag.pagerText()));
            pocsag.send();
            mark("send");
        } else if (mode == QLatin1String("epirb")) {
            epirb.setFrequencyHz(433.025e6);
            epirb.setLatitudeText(QStringLiteral("43 45 12.5 N"));
            epirb.setLongitudeText(QStringLiteral("7°25'30.2\"E"));
            epirb.setModulation(argc > 2 && QString::fromLatin1(argv[2]) == QLatin1String("pm") ? 1 : 0);
            epirb.setIntervalSec(2.5);
            epirb.setRandomize(false);
            epirb.setBurstCount(3);
            std::printf("FRAME %s valid=%d\n", qPrintable(epirb.frameHex()), epirb.frameValid());
            epirb.startRepeating();
        } else if (mode == QLatin1String("beacon")) {
            beacon.setFrequencyHz(121.375e6);
            beacon.start();
            // Live parameter change while on air, then stop.
            QTimer::singleShot(1500, &app, [&] { beacon.setDepth(0.5); });
            QTimer::singleShot(3000, &app, [&] { beacon.stop(); });
        } else if (mode == QLatin1String("guard")) {
            epirb.setFrequencyHz(406.025e6);
            std::printf("GUARD freqError='%s'\n", qPrintable(epirb.frequencyError()));
            epirb.sendOnce();
            beacon.setFrequencyHz(121.5e6);
            std::printf("GUARD beacon='%s'\n", qPrintable(beacon.frequencyError()));
            beacon.start();
            QTimer::singleShot(500, &app, [&] {
                std::printf("GUARD busy=%d\n", radio.busy());
                app.quit();
            });
        }
    });
    return app.exec();
}
