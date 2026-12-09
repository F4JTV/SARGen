// SPDX-License-Identifier: GPL-3.0-or-later
#include "UiSettings.h"

#include <QGuiApplication>
#include <QStyleHints>

namespace sargen {

UiSettings::UiSettings(QObject *parent) : QObject(parent)
{
    m_themeMode = m_settings.value(QStringLiteral("ui/themeMode"), static_cast<int>(Dark)).toInt();
    if (m_themeMode < Dark || m_themeMode > System)
        m_themeMode = Dark;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_themeMode == System)
            emit themeChanged();
    });
#endif
}

void UiSettings::setThemeMode(int mode)
{
    if (mode < Dark || mode > System || mode == m_themeMode)
        return;
    m_themeMode = mode;
    m_settings.setValue(QStringLiteral("ui/themeMode"), mode);
    emit themeChanged();
}

bool UiSettings::systemThemeSupported() const
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return true;
#else
    return false;
#endif
}

bool UiSettings::appImage() const
{
    // Set by the AppImage runtime, also with --appimage-extract-and-run.
    return qEnvironmentVariableIsSet("APPIMAGE");
}

bool UiSettings::dark() const
{
    switch (m_themeMode) {
    case Light:
        return false;
    case System:
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        return QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Light;
#else
        return true;
#endif
    default:
        return true;
    }
}

} // namespace sargen
