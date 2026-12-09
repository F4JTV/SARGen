// SPDX-License-Identifier: GPL-3.0-or-later
#include "AndroidUsb.h"

#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>
#include <QtCore/qcoreapplication_platform.h>

namespace sargen::androidusb {

namespace {
constexpr char kHelper[] = "org/sargen/UsbHelper";

QJniObject appContext()
{
    // Direct initialisation works whether context() returns jobject
    // (Qt < 6.7) or QJniObject (Qt >= 6.7).
    QJniObject ctx(QNativeInterface::QAndroidApplication::context());
    return ctx;
}

bool clearJavaException()
{
    QJniEnvironment env;
    return env.checkAndClearExceptions();
}
} // namespace

int openHackRf()
{
    QJniObject ctx = appContext();
    if (!ctx.isValid())
        return OpenFailed;
    const jint fd = QJniObject::callStaticMethod<jint>(kHelper, "open", "(Landroid/content/Context;)I",
                                                      ctx.object<jobject>());
    if (clearJavaException())
        return OpenFailed;
    return static_cast<int>(fd);
}

void closeHackRf()
{
    QJniObject::callStaticMethod<void>(kHelper, "close", "()V");
    clearJavaException();
}

QString describeHackRf()
{
    QJniObject ctx = appContext();
    if (!ctx.isValid())
        return {};
    const QJniObject s = QJniObject::callStaticObjectMethod(
        kHelper, "describe", "(Landroid/content/Context;)Ljava/lang/String;", ctx.object<jobject>());
    if (clearJavaException() || !s.isValid())
        return {};
    return s.toString();
}

QString statusText(int status)
{
    switch (status) {
    case NoDevice:
        return QStringLiteral("No HackRF connected (check the USB OTG adapter)");
    case PermissionPending:
        return QStringLiteral("USB permission needed: accept the Android dialog, then try again");
    default:
        return QStringLiteral("Android could not open the HackRF");
    }
}

void setKeepScreenOn(bool on)
{
    QJniObject ctx = appContext();
    if (!ctx.isValid())
        return;
    QJniObject::callStaticMethod<void>(kHelper, "setKeepScreenOn", "(Landroid/content/Context;Z)V",
                                       ctx.object<jobject>(), static_cast<jboolean>(on));
    clearJavaException();
}

} // namespace sargen::androidusb
