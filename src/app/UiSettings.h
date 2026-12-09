// SPDX-License-Identifier: GPL-3.0-or-later
// User-interface preferences exposed to QML as the "Ui" singleton.
#pragma once

#include <QObject>
#include <QSettings>

namespace sargen {

class UiSettings : public QObject
{
    Q_OBJECT
    // 0 = dark, 1 = light, 2 = follow the system colour scheme
    Q_PROPERTY(int themeMode READ themeMode WRITE setThemeMode NOTIFY themeChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY themeChanged)
    Q_PROPERTY(bool systemThemeSupported READ systemThemeSupported CONSTANT)
    // Running from an AppImage (libhackrf is bundled, udev rules are not).
    Q_PROPERTY(bool appImage READ appImage CONSTANT)

public:
    enum ThemeMode { Dark = 0, Light = 1, System = 2 };
    Q_ENUM(ThemeMode)

    explicit UiSettings(QObject *parent = nullptr);

    int themeMode() const { return m_themeMode; }
    void setThemeMode(int mode);
    bool dark() const;
    // QStyleHints::colorScheme() exists from Qt 6.5 on.
    bool systemThemeSupported() const;
    bool appImage() const;

signals:
    void themeChanged();

private:
    QSettings m_settings;
    int m_themeMode = Dark;
};

} // namespace sargen
