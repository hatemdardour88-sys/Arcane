#pragma once

#include <QColor>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

struct ThemeDefinition
{
    QString id = "midnight";
    QString name = "Midnight";
    QString appearance = "Dark";
    QStringList gradientStops = {"#272333", "#17151d", "#111018"};
    QString accent = "#c9a7ed";
    int gradientAngle = 135;
    int grain = 0;
    int glass = 24;
};

struct ThemePalette
{
    QString window;
    QString sidebar;
    QString surface;
    QString raised;
    QString text;
    QString muted;
    QString hover;
    QString selected;
    QString border;
    QString accent;
};

class ThemeManager final
{
public:
    static ThemeDefinition load(const QString &workspace);
    static void save(const QString &workspace, const ThemeDefinition &theme);
    static QList<ThemeDefinition> presets();
    static QJsonObject toJson(const ThemeDefinition &theme);
    static bool fromJson(const QJsonObject &json, ThemeDefinition *theme, QString *error = nullptr);
    static ThemePalette palette(const ThemeDefinition &theme, bool dark);
    static QString gradientStyle(const ThemeDefinition &theme, bool dark);
};
