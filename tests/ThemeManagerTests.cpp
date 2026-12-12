#include "ThemeManager.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>

#include <iostream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName("ARCANE-Tests");
    QCoreApplication::setApplicationName("ThemeManagerRegression");

    for (const ThemeDefinition &preset : ThemeManager::presets()) {
        ThemeDefinition parsed;
        QString error;
        if (!ThemeManager::fromJson(ThemeManager::toJson(preset), &parsed, &error)) {
            std::cerr << "Preset round-trip failed: " << error.toStdString() << '\n';
            return 1;
        }
        if (parsed.name != preset.name || parsed.gradientStops != preset.gradientStops ||
            parsed.appearance != preset.appearance) {
            std::cerr << "Preset values changed during JSON round-trip.\n";
            return 2;
        }
    }

    ThemeDefinition parsed;
    QString error;
    QJsonObject invalidRange = ThemeManager::toJson(ThemeManager::presets().first());
    invalidRange.insert("gradientAngle", 999);
    if (ThemeManager::fromJson(invalidRange, &parsed, &error)) {
        std::cerr << "Out-of-range gradient angle was accepted.\n";
        return 3;
    }

    QJsonObject invalidColor = ThemeManager::toJson(ThemeManager::presets().first());
    invalidColor.insert("accent", "not-a-color");
    if (ThemeManager::fromJson(invalidColor, &parsed, &error)) {
        std::cerr << "Invalid accent color was accepted.\n";
        return 4;
    }

    QTemporaryDir temporary;
    if (!temporary.isValid()) {
        std::cerr << "Could not create temporary settings directory.\n";
        return 5;
    }
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temporary.path());

    ThemeDefinition custom = ThemeManager::presets().at(2);
    custom.id = "custom";
    custom.name = "Regression Theme";
    custom.gradientAngle = 217;
    ThemeManager::save("Work / Research", custom);
    const ThemeDefinition restored = ThemeManager::load("Work / Research");
    if (restored.name != custom.name || restored.gradientAngle != custom.gradientAngle) {
        std::cerr << "Workspace theme persistence failed.\n";
        return 6;
    }

    std::cout << "ThemeManager regression checks passed.\n";
    return 0;
}
