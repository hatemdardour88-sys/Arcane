#include "ThemeManager.h"

#include <QApplication>
#include <QJsonArray>
#include <QSettings>
#include <QUrl>
#include <QJsonDocument>
#include <QtMath>

namespace {
QString settingsKey(const QString &workspace)
{
    return "themes/workspaces/" + QString::fromLatin1(QUrl::toPercentEncoding(workspace));
}

QColor validColor(const QString &value, const QColor &fallback)
{
    const QColor color(value);
    return color.isValid() ? color : fallback;
}

QColor mix(const QColor &a, const QColor &b, qreal amount)
{
    amount = qBound<qreal>(0.0, amount, 1.0);
    return QColor(qRound(a.red() * (1.0 - amount) + b.red() * amount),
                  qRound(a.green() * (1.0 - amount) + b.green() * amount),
                  qRound(a.blue() * (1.0 - amount) + b.blue() * amount));
}

QString cssGradient(const ThemeDefinition &theme, bool dark)
{
    const qreal radians = qDegreesToRadians(static_cast<qreal>(theme.gradientAngle));
    const qreal dx = qCos(radians) * 0.5;
    const qreal dy = qSin(radians) * 0.5;
    QStringList stops;
    const int count = qBound(2, theme.gradientStops.size(), 3);
    for (int i = 0; i < count; ++i) {
        QColor color = validColor(theme.gradientStops.value(i), QColor("#25212d"));
        color = dark ? color.darker(190) : mix(color, QColor("#ffffff"), 0.88);
        stops << QString("stop:%1 %2").arg(count == 1 ? 0.0 : qreal(i) / (count - 1), 0, 'f', 3)
                                      .arg(color.name(QColor::HexRgb));
    }
    return QString("qlineargradient(x1:%1,y1:%2,x2:%3,y2:%4,%5)")
        .arg(0.5 - dx, 0, 'f', 3).arg(0.5 - dy, 0, 'f', 3)
        .arg(0.5 + dx, 0, 'f', 3).arg(0.5 + dy, 0, 'f', 3)
        .arg(stops.join(","));
}
}

ThemeDefinition ThemeManager::load(const QString &workspace)
{
    QSettings settings;
    const QByteArray bytes = settings.value(settingsKey(workspace)).toByteArray();
    if (!bytes.isEmpty()) {
        const QJsonDocument document = QJsonDocument::fromJson(bytes);
        ThemeDefinition loaded;
        if (document.isObject() && fromJson(document.object(), &loaded))
            return loaded;
    }
    return presets().first();
}

void ThemeManager::save(const QString &workspace, const ThemeDefinition &theme)
{
    QSettings settings;
    settings.setValue(settingsKey(workspace), QJsonDocument(toJson(theme)).toJson(QJsonDocument::Compact));
    settings.sync();
}

QList<ThemeDefinition> ThemeManager::presets()
{
    return {
        {"graphite", "Graphite", "Dark", {"#495565", "#29313d", "#171d26"}, "#9db9dc", 145, 1, 18},
        {"midnight", "Midnight", "Dark", {"#51406b", "#292235", "#17151d"}, "#c9a7ed", 135, 2, 28},
        {"ocean", "Ocean", "Dark", {"#245c78", "#1b3448", "#151d2a"}, "#8ac9e8", 125, 3, 34},
        {"forest", "Forest", "Dark", {"#42634e", "#263c31", "#151e19"}, "#a9d1a9", 135, 4, 32},
        {"sunset", "Sunset", "Dark", {"#75465b", "#3a2838", "#1b1720"}, "#efb1a0", 120, 3, 30},
        {"rose", "Rose", "Light", {"#e9cbd6", "#d8b8c9", "#c9b8d7"}, "#9b5878", 135, 1, 16},
        {"paper", "Paper", "Light", {"#eee8dd", "#e4e0ec", "#d8dce8"}, "#6c668d", 135, 0, 10},
        {"aurora", "Aurora", "Dark", {"#3d6a69", "#34304e", "#1b1a2a"}, "#a5d9d0", 155, 4, 38}
    };
}

QJsonObject ThemeManager::toJson(const ThemeDefinition &theme)
{
    QJsonArray stops;
    for (const QString &stop : theme.gradientStops) stops.append(stop);
    return {
        {"schemaVersion", 1}, {"id", theme.id}, {"name", theme.name},
        {"appearance", theme.appearance}, {"gradientStops", stops},
        {"accent", theme.accent}, {"gradientAngle", theme.gradientAngle},
        {"grain", theme.grain}, {"glass", theme.glass}
    };
}

bool ThemeManager::fromJson(const QJsonObject &json, ThemeDefinition *theme, QString *error)
{
    auto fail = [&](const QString &message) {
        if (error) *error = message;
        return false;
    };
    if (!theme) return fail("No theme destination was provided.");
    if (json.value("schemaVersion").toInt() != 1)
        return fail("This theme file uses an unsupported schema version.");
    const QString appearance = json.value("appearance").toString("Dark");
    if (appearance != "Dark" && appearance != "Light" && appearance != "System")
        return fail("Appearance must be Dark, Light, or System.");
    const QJsonArray array = json.value("gradientStops").toArray();
    if (array.size() < 2 || array.size() > 3)
        return fail("A theme must contain two or three gradient colours.");
    QStringList stops;
    for (const QJsonValue &value : array) {
        const QColor color(value.toString());
        if (!value.isString() || !color.isValid())
            return fail("One of the gradient colours is invalid.");
        stops << color.name(QColor::HexRgb);
    }
    const QColor accent(json.value("accent").toString());
    if (!accent.isValid()) return fail("The accent colour is invalid.");
    const int angle = json.value("gradientAngle").toInt(135);
    const int grain = json.value("grain").toInt(0);
    const int glass = json.value("glass").toInt(24);
    if (angle < 0 || angle > 360 || grain < 0 || grain > 12 || glass < 0 || glass > 60)
        return fail("A theme setting is outside its supported range.");
    theme->id = json.value("id").toString("custom");
    theme->name = json.value("name").toString("Custom").left(48);
    theme->appearance = appearance;
    theme->gradientStops = stops;
    theme->accent = accent.name(QColor::HexRgb);
    theme->gradientAngle = angle;
    theme->grain = grain;
    theme->glass = glass;
    return true;
}

ThemePalette ThemeManager::palette(const ThemeDefinition &theme, bool dark)
{
    const QColor base = validColor(theme.gradientStops.value(0), QColor("#272333"));
    const QColor accent = validColor(theme.accent, dark ? QColor("#c9a7ed") : QColor("#79539a"));
    const QColor window = dark ? mix(base, QColor("#111018"), 0.72)
                               : mix(base, QColor("#ffffff"), 0.90);
    const QColor sidebar = dark ? mix(window, QColor("#ffffff"), 0.035)
                                : mix(window, QColor("#292532"), 0.055);
    const QColor surface = dark ? QColor("#25212d") : QColor("#ffffff");
    const QColor raised = dark ? QColor("#2b2634") : QColor("#faf9fc");
    const QColor text = dark ? QColor("#f4f0f7") : QColor("#292532");
    const QColor muted = dark ? QColor("#a49bad") : QColor("#777181");
    const QColor hover = dark ? QColor("#302b3a") : QColor("#e6e1ec");
    const QColor selected = mix(hover, accent, dark ? 0.13 : 0.17);
    const QColor border = dark ? QColor("#383241") : QColor("#dfd9e6");
    return {
        cssGradient(theme, dark), sidebar.name(QColor::HexRgb),
        QString("rgba(%1,%2,%3,%4)").arg(surface.red()).arg(surface.green()).arg(surface.blue()).arg(qBound(135, 255 - theme.glass * 2, 255)), raised.name(QColor::HexRgb),
        text.name(QColor::HexRgb), muted.name(QColor::HexRgb),
        hover.name(QColor::HexRgb), selected.name(QColor::HexRgb),
        border.name(QColor::HexRgb), accent.name(QColor::HexRgb)
    };
}

QString ThemeManager::gradientStyle(const ThemeDefinition &theme, bool dark)
{
    return cssGradient(theme, dark);
}
