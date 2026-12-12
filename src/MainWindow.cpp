#include "MainWindow.h"

#include <QAction>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QColorDialog>
#include <QSlider>
#include <QRandomGenerator>
#include <QImage>
#include <QJsonDocument>
#include <QUrl>
#include <QPixmap>
#include <QtMath>
#include <QSignalBlocker>
#include <QApplication>
#include <QScreen>
#include <QPalette>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QFrame>
#include <QKeySequence>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QShortcut>
#include <QTabBar>
#include <QTabWidget>
#include <QStackedWidget>
#include <QSplitter>
#include <QTextEdit>
#include <QTextBlock>
#include <QKeyEvent>
#include <QTextCursor>
#include <QTextList>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QToolBar>
#include <QUuid>
#include <QToolButton>
#include <QVBoxLayout>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QMutex>
#include <QMutexLocker>
#include <QSet>
#include <QWebEngineDesktopMediaRequest>
#include <QWebEngineFullScreenRequest>
#include <QWebEngineNewWindowRequest>
#include <QListView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineCookieStore>
#include <QWebEngineUrlRequestInterceptor>
#include <QWebEngineUrlRequestInfo>
#include <QMessageBox>
#include <QMenu>
#include <QDialog>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QTextEdit>
#include <QInputDialog>
#include <QSettings>
#include <QDateTime>
#include <QCloseEvent>
#include <QFormLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QFont>
#include <QStyle>
#include <QFileDialog>
#include <functional>
#include <memory>
#include <utility>
#include <QCheckBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QTemporaryDir>
#include <QUuid>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QWebEngineDownloadRequest>
#include <QStatusBar>
#include <QWebEngineSettings>
#include <QWebEngineView>
#include <QWidget>
#include <QUrlQuery>
#include <QTimer>
#include <QEasingCurve>
#include <QMouseEvent>
#include <QWindow>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#endif

class BasicRequestBlocker final : public QWebEngineUrlRequestInterceptor
{
public:
    explicit BasicRequestBlocker(QObject *parent = nullptr)
        : QWebEngineUrlRequestInterceptor(parent)
    {
        m_builtinHosts = {
            "doubleclick.net", "googlesyndication.com", "googleadservices.com",
            "googletagmanager.com", "google-analytics.com", "adservice.google.com",
            "ads.yahoo.com", "adnxs.com", "taboola.com", "outbrain.com",
            "scorecardresearch.com", "hotjar.com", "segment.io",
            "criteo.com", "criteo.net", "pubmatic.com", "openx.net",
            "rubiconproject.com", "casalemedia.com", "amplitude.com",
            "branch.io", "adjust.com", "appsflyer.com"
        };
        m_blockedHosts = m_builtinHosts;
    }

    void setEnabled(bool enabled)
    {
        QMutexLocker lock(&m_mutex);
        m_enabled = enabled;
    }

    void setUserAllowedHosts(const QStringList &hosts)
    {
        QSet<QString> normalized;
        for (const QString &host : hosts) {
            const QString value = host.trimmed().toLower();
            if (!value.isEmpty() && value.contains('.') && !value.contains('/') &&
                !value.contains(' ') && !value.contains('@'))
                normalized.insert(value);
        }
        QMutexLocker lock(&m_mutex);
        m_userAllowedHosts = normalized;
    }

    void replaceFilterList(const QString &contents)
    {
        QSet<QString> blocked;
        QSet<QString> allowed;
        const QStringList lines = contents.split('\n');
        const QRegularExpression domainRule(R"(^(?:@@)?\|\|([^/^$*]+))");
        for (QString line : lines) {
            line = line.trimmed();
            if (line.isEmpty() || line.startsWith('!') || line.startsWith('[') ||
                line.startsWith('#')) continue;
            const auto match = domainRule.match(line);
            if (!match.hasMatch()) continue;
            QString host = match.captured(1).toLower();
            while (host.endsWith('^') || host.endsWith('.')) host.chop(1);
            if (host.isEmpty() || !host.contains('.') || host.contains(' ')) continue;
            if (line.startsWith("@@")) allowed.insert(host);
            else blocked.insert(host);
        }
        QMutexLocker lock(&m_mutex);
        m_blockedHosts = m_builtinHosts;
        m_blockedHosts.unite(blocked);
        m_allowedHosts = allowed;
    }

    void interceptRequest(QWebEngineUrlRequestInfo &info) override
    {
        const QString host = info.requestUrl().host().toLower();
        if (host.isEmpty()) return;
        QMutexLocker lock(&m_mutex);
        if (!m_enabled) return;
        if (matchesDomain(m_userAllowedHosts, host)) return;
        if (matchesDomain(m_allowedHosts, host)) return;
        if (matchesDomain(m_blockedHosts, host)) info.block(true);
    }

private:
    static bool matchesDomain(const QSet<QString> &rules, const QString &host)
    {
        if (rules.contains(host)) return true;
        int separator = host.indexOf('.');
        while (separator >= 0) {
            if (rules.contains(host.mid(separator + 1))) return true;
            separator = host.indexOf('.', separator + 1);
        }
        return false;
    }

    QMutex m_mutex;
    QSet<QString> m_builtinHosts;
    QSet<QString> m_blockedHosts;
    QSet<QString> m_allowedHosts;
    QSet<QString> m_userAllowedHosts;
    bool m_enabled = true;
};

namespace {
void applySecureWebSettings(QWebEngineView *view)
{
    if (!view || !view->settings()) return;
    auto *settings = view->settings();
    settings->setAttribute(QWebEngineSettings::PluginsEnabled, false);
    settings->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, true);
    settings->setAttribute(QWebEngineSettings::JavascriptCanAccessClipboard, false);
    settings->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, false);
    settings->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, false);
    settings->setAttribute(QWebEngineSettings::AllowRunningInsecureContent, false);
    // Keep WebRTC conferencing capabilities available. Actual camera, microphone,
    // and screen-capture access must still be mediated by per-site permission UI.
    settings->setAttribute(QWebEngineSettings::ScreenCaptureEnabled, true);
    settings->setAttribute(QWebEngineSettings::FullScreenSupportEnabled, true);
    settings->setAttribute(QWebEngineSettings::NavigateOnDropEnabled, false);
}

QIcon makeSidebarIcon(const QString &name)
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(QColor("#9b91a6"), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    QPainterPath path;
    if (name == "home") {
        path.moveTo(3.5, 10.5); path.lineTo(12, 3.8); path.lineTo(20.5, 10.5);
        path.moveTo(6.5, 9.5); path.lineTo(6.5, 20); path.lineTo(17.5, 20); path.lineTo(17.5, 9.5);
        path.moveTo(10, 20); path.lineTo(10, 14); path.lineTo(14, 14); path.lineTo(14, 20);
        p.drawPath(path);
    } else if (name == "note") {
        p.drawRoundedRect(QRectF(5, 3.5, 14, 17), 2.5, 2.5);
        p.drawLine(8, 8, 16, 8); p.drawLine(8, 12, 16, 12); p.drawLine(8, 16, 14, 16);
    } else if (name == "bookmark") {
        path.moveTo(6, 4); path.lineTo(18, 4); path.lineTo(18, 20); path.lineTo(12, 16); path.lineTo(6, 20); path.closeSubpath();
        p.drawPath(path);
    } else if (name == "history") {
        p.drawEllipse(QRectF(4, 4, 16, 16)); p.drawLine(12, 7, 12, 12); p.drawLine(12, 12, 16, 14);
        p.drawLine(3, 5, 3, 9); p.drawLine(3, 5, 7, 5);
    } else if (name == "download") {
        p.drawLine(12, 3, 12, 15); p.drawLine(7, 10, 12, 15); p.drawLine(17, 10, 12, 15);
        path.moveTo(4, 17); path.lineTo(4, 20); path.lineTo(20, 20); path.lineTo(20, 17); p.drawPath(path);
    } else if (name == "import") {
        p.drawLine(3, 7, 13, 7); p.drawLine(9, 3, 13, 7); p.drawLine(9, 11, 13, 7);
        path.moveTo(14, 11); path.lineTo(14, 19); path.lineTo(20, 19); path.lineTo(20, 11); p.drawPath(path);
    } else if (name == "shield" || name == "privacy") {
        path.moveTo(12, 3); path.lineTo(19, 6); path.lineTo(18, 14); path.quadTo(16, 19, 12, 21);
        path.quadTo(8, 19, 6, 14); path.lineTo(5, 6); path.closeSubpath(); p.drawPath(path);
        p.drawLine(9, 12, 11, 14); p.drawLine(11, 14, 15, 9);
    } else if (name == "appearance") {
        p.drawEllipse(QRectF(4, 4, 16, 16)); p.drawLine(12, 4, 12, 20);
    } else if (name == "sparkles") {
        path.moveTo(12, 3); path.lineTo(14, 10); path.lineTo(21, 12); path.lineTo(14, 14); path.lineTo(12, 21); path.lineTo(10, 14); path.lineTo(3, 12); path.lineTo(10, 10); path.closeSubpath();
        p.drawPath(path);
    } else if (name == "settings") {
        p.drawEllipse(QRectF(8, 8, 8, 8)); p.drawEllipse(QRectF(10.5, 10.5, 3, 3));
        for (int i = 0; i < 8; ++i) { const qreal a = i * 3.141592653589793 / 4.0; p.drawLine(QPointF(12 + 5.2 * qCos(a), 12 + 5.2 * qSin(a)), QPointF(12 + 8.5 * qCos(a), 12 + 8.5 * qSin(a))); }
    } else if (name == "help") {
        p.drawEllipse(QRectF(4, 4, 16, 16)); p.drawText(QRectF(4, 3, 16, 18), Qt::AlignCenter, "?");
    } else if (name == "sidebar") {
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2, 2); p.drawLine(9, 4, 9, 20);
    } else if (name == "back" || name == "forward") {
        const bool back = name == "back";
        p.drawLine(back ? 19 : 5, 12, back ? 5 : 19, 12);
        p.drawLine(back ? 5 : 19, 12, back ? 11 : 13, 6);
        p.drawLine(back ? 5 : 19, 12, back ? 11 : 13, 18);
    } else if (name == "reload") {
        p.drawArc(QRectF(4, 4, 16, 16), 35 * 16, 285 * 16);
        p.drawLine(16, 4, 20, 5); p.drawLine(20, 5, 19, 9);
    } else if (name == "split") {
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2, 2); p.drawLine(12, 4, 12, 20);
    } else if (name == "warning") {
        path.moveTo(12, 3); path.lineTo(21, 20); path.lineTo(3, 20); path.closeSubpath();
        p.drawPath(path);
        p.drawLine(12, 9, 12, 14);
        p.drawPoint(12, 17);
    } else if (name == "page") {
        p.drawRoundedRect(QRectF(5, 3.5, 14, 17), 2.2, 2.2);
        p.drawLine(8, 8, 16, 8);
        p.drawLine(8, 12, 15, 12);
        p.drawLine(8, 16, 13, 16);
    } else if (name == "private") {
        path.moveTo(2.5, 12); path.quadTo(12, 2, 21.5, 12); path.quadTo(12, 22, 2.5, 12); p.drawPath(path);
        p.drawEllipse(QRectF(9, 9, 6, 6));
    } else if (name == "new") {
        p.drawLine(12, 4, 12, 20); p.drawLine(4, 12, 20, 12);
    }
    return QIcon(pixmap);
}

QIcon makeFavoriteIcon(const QString &host)
{
    static const QStringList tones = {
        "#526D91", "#655C88", "#3F7774", "#8A5D6A",
        "#647D8F", "#806D55", "#536F79", "#755B7D"
    };
    const int tone = static_cast<int>(qHash(host.toLower()) % static_cast<uint>(tones.size()));
    QPixmap pixmap(40, 40);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(tones.at(tone)));
    painter.drawRoundedRect(QRectF(1, 1, 38, 38), 12, 12);
    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(17);
    painter.setFont(font);
    painter.setPen(QColor("#ffffff"));
    const QString letter = host.trimmed().isEmpty() ? QString("?") : host.left(1).toUpper();
    painter.drawText(pixmap.rect(), Qt::AlignCenter, letter);
    return QIcon(pixmap);
}

class SlashNotesEditor final : public QTextEdit
{
public:
    using CommandHandler = std::function<void(const QString &)>;
    explicit SlashNotesEditor(QWidget *parent = nullptr) : QTextEdit(parent) {}
    void setCommandHandler(CommandHandler handler) { m_handler = std::move(handler); }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            const QTextCursor hit = cursorForPosition(event->pos());
            const QString line = hit.block().text();
            if ((line.startsWith(QString::fromUtf8("☐ ")) ||
                 line.startsWith(QString::fromUtf8("☑ "))) && hit.positionInBlock() <= 2) {
                toggleTodo(hit.block());
                event->accept();
                return;
            }
        }
        QTextEdit::mousePressEvent(event);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        const QTextCursor current = textCursor();
        const QString line = current.block().text();
        if (event->key() == Qt::Key_Space && current.positionInBlock() <= 2 &&
            (line.startsWith(QString::fromUtf8("☐ ")) ||
             line.startsWith(QString::fromUtf8("☑ ")))) {
            toggleTodo(current.block());
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_Slash && current.block().text().trimmed().isEmpty()) {
            QMenu menu(this);
            const QList<QPair<QString,QString>> commands = {
                {"Text","text"},{"Heading 1","h1"},{"Heading 2","h2"},{"Heading 3","h3"},
                {"Bulleted list","bullets"},{"Numbered list","numbers"},{"To-do item","todo"},
                {"Quote","quote"},{"Code block","code"},{"Callout","callout"},{"Table","table"},{"Divider","divider"}
            };
            for (const auto &entry : commands) {
                QAction *action = menu.addAction(entry.first);
                action->setData(entry.second);
            }
            QAction *chosen = menu.exec(mapToGlobal(cursorRect().bottomRight()));
            if (chosen && m_handler) m_handler(chosen->data().toString());
            event->accept();
            return;
        }
        QTextEdit::keyPressEvent(event);
    }

private:
    void toggleTodo(const QTextBlock &block)
    {
        const QString line = block.text();
        if (!line.startsWith(QString::fromUtf8("☐ ")) &&
            !line.startsWith(QString::fromUtf8("☑ "))) return;
        QTextCursor cursor(block);
        cursor.beginEditBlock();
        cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        cursor.insertText(line.startsWith(QString::fromUtf8("☐ "))
            ? QString::fromUtf8("☑") : QString::fromUtf8("☐"));
        cursor.endEditBlock();
        setTextCursor(cursor);
    }

    CommandHandler m_handler;
};

class WindowDragArea final : public QWidget
{
public:
    explicit WindowDragArea(QMainWindow *window, QWidget *parent = nullptr)
        : QWidget(parent), m_window(window)
    {
        setCursor(Qt::ArrowCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        setMinimumHeight(34);
    }
protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_window && m_window->windowHandle())
            m_window->windowHandle()->startSystemMove();
        QWidget::mousePressEvent(event);
    }
    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_window) {
            if (m_window->isMaximized()) m_window->showNormal();
            else m_window->showMaximized();
            event->accept();
            return;
        }
        QWidget::mouseDoubleClickEvent(event);
    }
private:
    QMainWindow *m_window = nullptr;
};

QString newTabHtml(bool dark, const QString &searchEngine)
{
    const QString background = dark ? "#17151d" : "#f5f3f8";
    const QString foreground = dark ? "#f5f2f8" : "#282432";
    const QString muted = dark ? "#a9a2b2" : "#777181";
    const QString border = dark ? "#393442" : "#e2dce9";
    const QString surface = dark ? "#211e29" : "#ffffff";
    QString shortcuts;
    QSettings settings;
    const QVariantList links = settings.value("home/shortcuts").toList();
    for (const QVariant &item : links) {
        const QVariantMap link = item.toMap();
        const QUrl url(link.value("url").toString());
        if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http")) continue;
        const QString safeUrl = url.toString(QUrl::FullyEncoded).toHtmlEscaped();
        const QString safeTitle = link.value("title").toString().toHtmlEscaped();
        shortcuts += QString("<a class='shortcut' href='%1'><span class='shortcut-mark'>↗</span><span>%2</span></a>").arg(safeUrl, safeTitle);
    }
    QString searchEndpoint = "https://www.google.com/search";
    if (searchEngine == "Bing") searchEndpoint = "https://www.bing.com/search";
    else if (searchEngine == "DuckDuckGo") searchEndpoint = "https://duckduckgo.com/";
    else if (searchEngine == "Brave Search") searchEndpoint = "https://search.brave.com/search";
    return QString(R"HTML(
<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<style>
:root{color-scheme:%8}*{box-sizing:border-box}body{margin:0;min-height:100vh;background:%1;color:%2;font:14px 'Segoe UI',sans-serif;display:grid;place-items:center;overflow:hidden}
body:before{content:'';position:fixed;width:660px;height:660px;left:50%;top:44%;transform:translate(-50%,-50%);background:radial-gradient(circle,%9 0,transparent 68%);pointer-events:none;opacity:.8}
main{position:relative;width:min(720px,86vw);margin-top:-3vh}.eyebrow{font-size:11px;font-weight:700;letter-spacing:.25em;text-transform:uppercase;color:%3;display:flex;align-items:center;gap:10px}.eyebrow:before{content:'';width:7px;height:7px;border-radius:50%;background:#c69af4;box-shadow:0 0 16px #c69af4}
h1{font-size:44px;line-height:1.08;letter-spacing:-.055em;margin:20px 0 10px;font-weight:650}p{color:%3;font-size:15px;margin:0 0 34px}
.search{height:58px;display:flex;align-items:center;padding:0 18px;border:1px solid %4;border-radius:17px;background:%5;box-shadow:0 12px 42px rgba(0,0,0,.10);gap:13px}
.search span{font-size:19px;color:%3}.search input{border:0;outline:0;background:transparent;color:%2;flex:1;font:15px 'Segoe UI',sans-serif;min-width:0}.search input::placeholder{color:%3}.search kbd{font:11px 'Segoe UI',sans-serif;color:%3;border:1px solid %4;border-radius:6px;padding:4px 7px}
.section{display:flex;align-items:center;justify-content:space-between;margin:36px 2px 13px}.section strong{font-size:11px;letter-spacing:.14em;text-transform:uppercase;color:%3}.section small{font-size:11px;color:%3}
.links{display:grid;grid-template-columns:repeat(auto-fit,minmax(145px,1fr));gap:10px}.shortcut{min-height:56px;display:flex;align-items:center;gap:12px;padding:12px 14px;border:1px solid %4;border-radius:13px;background:%5;color:%2;text-decoration:none;font-size:13px;transition:transform .18s ease,border-color .18s ease,background .18s ease}.shortcut:hover{transform:translateY(-2px);border-color:#a98acb;background:%10}.shortcut-mark{width:28px;height:28px;border-radius:9px;display:grid;place-items:center;background:%11;color:%12;font-size:14px}
.footer{margin-top:34px;color:%3;font-size:11px;display:flex;justify-content:space-between}.footer span{opacity:.9}
@media(max-width:600px){h1{font-size:34px}.links{grid-template-columns:repeat(2,minmax(0,1fr))}.footer{display:none}}
</style></head><body><main>
<div class="eyebrow">ARCANE · YOUR BROWSER</div><h1>A little more room<br>to think.</h1><p>Your tabs, spaces and ideas — right where you left them.</p>
<form class="search" action="%7" method="get"><span>⌕</span><input name="q" autofocus autocomplete="off" placeholder="Search the web or enter an address"><kbd>ENTER ↵</kbd></form>
<div class="section"><strong>Quick links</strong><small>Pick up where you left off</small></div><div class="links">%6</div>
<div class="footer"><span>Private by design. Yours by default.</span><span>Ctrl + L · Focus address bar</span></div>
</main></body></html>
)HTML").arg(background).arg(foreground).arg(muted).arg(border).arg(surface).arg(shortcuts)
        .arg(searchEndpoint.toHtmlEscaped()).arg(dark ? "dark" : "light")
        .arg(dark ? "rgba(153,113,190,.17)" : "rgba(180,145,210,.16)")
        .arg(dark ? "#292431" : "#f8f5fb").arg(dark ? "#33283e" : "#f0e9f7")
        .arg(dark ? "#d7b8f4" : "#765391");
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    if (QScreen *screen = QApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        const int minWidth = qMax(760, qMin(980, available.width() - 24));
        const int minHeight = qMax(560, qMin(640, available.height() - 24));
        setMinimumSize(minWidth, minHeight);
        const int width = qBound(minWidth, qMin(1440, available.width() - 24), 1440);
        const int height = qBound(minHeight, qMin(900, available.height() - 24), 900);
        resize(width, height);
        move(available.center() - QPoint(width / 2, height / 2));
    } else {
        setMinimumSize(980, 640);
        resize(1200, 800);
    }
    setWindowIcon(QIcon(":/assets/arcane.png"));
    QSettings appearanceSettings;
    m_themeMode = appearanceSettings.value("appearance/mode", "Dark").toString();
    m_darkTheme = m_themeMode == "System"
        ? QApplication::palette().color(QPalette::Window).lightness() < 128
        : m_themeMode != "Light";
    m_searchEngine = appearanceSettings.value("browser/searchEngine", "Google").toString();
    m_networkManager = new QNetworkAccessManager(this);
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString profilePath = QDir(appData).filePath("BrowserProfile");
    const QString cachePath = QDir(appData).filePath("BrowserCache");
    QDir().mkpath(profilePath);
    QDir().mkpath(cachePath);
    m_regularProfile = new QWebEngineProfile("ARCANE-Regular", qApp);
    m_regularProfile->setPersistentStoragePath(profilePath);
    m_regularProfile->setCachePath(cachePath);
    m_regularProfile->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
    m_regularProfile->setHttpCacheMaximumSize(256 * 1024 * 1024);
    m_regularProfile->setPersistentCookiesPolicy(QWebEngineProfile::AllowPersistentCookies);
    m_regularProfile->setPersistentPermissionsPolicy(QWebEngineProfile::PersistentPermissionsPolicy::AskEveryTime);
    m_requestBlocker = new BasicRequestBlocker(m_regularProfile);
    QSettings privacySettings;
    m_requestBlocker->setEnabled(privacySettings.value("privacy/adBlockingEnabled", true).toBool());
    m_requestBlocker->setUserAllowedHosts(privacySettings.value("privacy/allowedHosts").toStringList());
    m_regularProfile->setUrlRequestInterceptor(m_requestBlocker);
    loadFilterLists();
    connect(m_regularProfile, &QWebEngineProfile::downloadRequested, this,
        [this](QWebEngineDownloadRequest *download) { handleDownload(download, false); });
    buildInterface();
    setTheme(m_darkTheme);
    if (!restoreSession()) addTab();
    m_memoryPolicyTimer = new QTimer(this);
    m_memoryPolicyTimer->setInterval(15000);
    connect(m_memoryPolicyTimer, &QTimer::timeout, this, &MainWindow::applyMemoryPolicy);
    m_memoryPolicyTimer->start();
    QTimer::singleShot(0, this, [this] { showFirstRunTutorial(); });
}

void MainWindow::buildInterface()
{
    m_central = new QWidget(this);
    auto *root = new QVBoxLayout(m_central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *titleBar = new QWidget(m_central);
    titleBar->setObjectName("windowTitleBar");
    titleBar->setFixedHeight(38);
    auto *titleLayout = new QHBoxLayout(titleBar);
    titleLayout->setContentsMargins(14, 0, 7, 0);
    titleLayout->setSpacing(8);
    auto *titleIcon = new QLabel(titleBar);
    titleIcon->setObjectName("windowTitleIcon");
    titleIcon->setFixedSize(20, 20);
    titleIcon->setPixmap(QIcon(":/assets/arcane.png").pixmap(QSize(20, 20)));
    titleLayout->addWidget(titleIcon);
    auto *titleBrand = new QLabel("ARCANE", titleBar);
    titleBrand->setObjectName("windowTitleBrand");
    titleLayout->addWidget(titleBrand);
    auto *dragArea = new WindowDragArea(this, titleBar);
    titleLayout->addWidget(dragArea, 1);
    auto makeWindowButton = [titleBar](QStyle::StandardPixmap standardIcon, const QString &name) {
        auto *button = new QToolButton(titleBar);
        button->setObjectName(name);
        button->setIcon(titleBar->style()->standardIcon(standardIcon));
        button->setIconSize(QSize(11, 11));
        button->setFixedSize(42, 30);
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
        return button;
    };
    auto *minimizeButton = makeWindowButton(QStyle::SP_TitleBarMinButton, "windowMinimize");
    auto *maximizeButton = makeWindowButton(QStyle::SP_TitleBarMaxButton, "windowMaximize");
    auto *closeButton = makeWindowButton(QStyle::SP_TitleBarCloseButton, "windowClose");
    titleLayout->addWidget(minimizeButton);
    titleLayout->addWidget(maximizeButton);
    titleLayout->addWidget(closeButton);
    connect(minimizeButton, &QToolButton::clicked, this, &QWidget::showMinimized);
    connect(maximizeButton, &QToolButton::clicked, this, [this] {
        if (isMaximized()) showNormal();
        else showMaximized();
    });
    connect(closeButton, &QToolButton::clicked, this, &QWidget::close);
    root->addWidget(titleBar);

    auto *body = new QWidget(m_central);
    auto *bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);

    m_sidebar = new QWidget(body);
    m_sidebar->setObjectName("sidebar");
    m_sidebar->setMinimumWidth(252);
    m_sidebar->setMaximumWidth(252);
    auto *sidebarRoot = new QVBoxLayout(sidebarContent);
    sidebarRoot->setContentsMargins(0, 0, 0, 0);
    sidebarRoot->setSpacing(0);
    auto *sidebarScroll = new QScrollArea(sidebarContent);
    sidebarScroll->setObjectName("sidebarScroll");
    sidebarScroll->setWidgetResizable(true);
    sidebarScroll->setFrameShape(QFrame::NoFrame);
    sidebarScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sidebarScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    auto *sidebarContent = new QWidget(sidebarScroll);
    sidebarContent->setObjectName("sidebarContent");
    auto *side = new QVBoxLayout(sidebarContent);
    side->setContentsMargins(16, 20, 12, 16);
    side->setSpacing(8);
    sidebarScroll->setWidget(sidebarContent);
    sidebarRoot->addWidget(sidebarScroll);

    auto *brand = new QPushButton("ARCANE", sidebarContent);
    brand->setObjectName("brand");
    brand->setIcon(QIcon(":/assets/arcane.png"));
    brand->setIconSize(QSize(30, 30));
    brand->setCursor(Qt::PointingHandCursor);
    side->addWidget(brand);

    auto *newTabButton = new QPushButton("New tab", sidebarContent);
    newTabButton->setObjectName("sideAction");
    newTabButton->setIcon(makeSidebarIcon("new"));
    newTabButton->setIconSize(QSize(17, 17));
    connect(newTabButton, &QPushButton::clicked, this, [this] { addTab(); });
    side->addWidget(newTabButton);

    auto *workspaceLabel = new QPushButton("WORKSPACE", sidebarContent);
    workspaceLabel->setObjectName("sectionLabel");
    workspaceLabel->setEnabled(false);
    side->addWidget(workspaceLabel);
    m_workspaceSelector = new QComboBox(sidebarContent);
    m_workspaceSelector->setObjectName("workspaceSelector");
    QSettings workspaceSettings;
    QStringList workspaces = workspaceSettings.value("browser/workspaces").toStringList();
    if (workspaces.isEmpty()) workspaces = {"Personal"};
    m_currentWorkspace = workspaceSettings.value("browser/currentWorkspace", workspaces.first()).toString();
    if (!workspaces.contains(m_currentWorkspace)) m_currentWorkspace = workspaces.first();
    m_workspaceSelector->addItems(workspaces);
    m_workspaceSelector->setCurrentText(m_currentWorkspace);
    side->addWidget(m_workspaceSelector);
    auto *addWorkspace = new QPushButton("Manage workspaces", sidebarContent);
    addWorkspace->setObjectName("navItem");
    side->addWidget(addWorkspace);
    connect(addWorkspace, &QPushButton::clicked, this, &MainWindow::manageWorkspaces);

    auto *favoritesHeader = new QHBoxLayout();
    auto *favoritesLabel = new QLabel("FAVORITES", sidebarContent);
    favoritesLabel->setObjectName("sectionLabel");
    favoritesHeader->addWidget(favoritesLabel);
    favoritesHeader->addStretch();
    auto *editFavorites = new QToolButton(sidebarContent);
    editFavorites->setObjectName("favoriteMoreButton");
    editFavorites->setText("···");
    editFavorites->setToolTip("Manage favorites");
    editFavorites->setCursor(Qt::PointingHandCursor);
    favoritesHeader->addWidget(editFavorites);
    side->addLayout(favoritesHeader);
    connect(editFavorites, &QToolButton::clicked, this, &MainWindow::customizeHomePage);

    m_sidebarFavorites = new QWidget(sidebarContent);
    m_sidebarFavorites->setObjectName("favoritePanel");
    auto *favoriteGrid = new QGridLayout(m_sidebarFavorites);
    favoriteGrid->setContentsMargins(1, 0, 1, 0);
    favoriteGrid->setHorizontalSpacing(7);
    favoriteGrid->setVerticalSpacing(7);
    side->addWidget(m_sidebarFavorites);
    syncSidebarFavorites();

    auto *tabsLabel = new QLabel("TABS", sidebarContent);
    tabsLabel->setObjectName("sectionLabel");
    side->addWidget(tabsLabel);
    m_sidebarTabList = new QListWidget(sidebarContent);
    m_sidebarTabList->setObjectName("sidebarTabs");
    m_sidebarTabList->setFrameShape(QFrame::NoFrame);
    m_sidebarTabList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_sidebarTabList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_sidebarTabList->setContextMenuPolicy(Qt::CustomContextMenu);
    side->addWidget(m_sidebarTabList, 1);
    connect(m_sidebarTabList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (!m_sidebarTabList || row < 0) return;
        const auto *item = m_sidebarTabList->item(row);
        if (!item) return;
        const QVariant target = item->data(Qt::UserRole);
        if (!target.isValid()) return;
        const int tabIndex = target.toInt();
        if (tabIndex >= 0 && tabIndex < m_tabs->count())
            m_tabs->setCurrentIndex(tabIndex);
    });
    connect(m_sidebarTabList, &QListWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        auto *item = m_sidebarTabList->itemAt(position);
        if (!item) return;
        const int index = item->data(Qt::UserRole).toInt();
        QWidget *page = m_tabs->widget(index);
        if (!page) return;
        m_tabs->setCurrentIndex(index);
        QMenu menu(this);
        QAction *pin = menu.addAction(page->property("pinned").toBool() ? "Unpin tab" : "Pin tab");
        QAction *duplicate = menu.addAction("Duplicate tab");
        menu.addSeparator();
        QAction *close = menu.addAction("Close tab");
        QAction *chosen = menu.exec(m_sidebarTabList->mapToGlobal(position));
        if (chosen == pin) {
            page->setProperty("pinned", !page->property("pinned").toBool());
            syncSidebarTabs();
        } else if (chosen == duplicate) {
            const auto views = page->findChildren<QWebEngineView *>();
            if (!views.isEmpty()) addTab(views.first()->url(), page->property("privateMode").toBool());
        } else if (chosen == close) {
            const auto views = page->findChildren<QWebEngineView *>();
            if (!views.isEmpty() && !page->property("privateMode").toBool()) {
                m_closedTabs.prepend(qMakePair(views.first()->url(), m_tabs->tabText(index)));
                if (m_closedTabs.size() > 10) m_closedTabs.removeLast();
            }
            m_tabs->removeTab(index);
            page->deleteLater();
            cleanupPrivateSession();
            if (m_tabs->count() == 0) addTab();
            syncSidebarTabs();
        }
    });

    auto *home = new QPushButton("Home", sidebarContent);
    auto *notes = new QPushButton("Notes", sidebarContent);
    auto *bookmarks = new QPushButton("Bookmarks", sidebarContent);
    home->setIcon(makeSidebarIcon("home"));
    notes->setIcon(makeSidebarIcon("note"));
    bookmarks->setIcon(makeSidebarIcon("bookmark"));
    for (auto *button : {home, notes, bookmarks}) button->setIconSize(QSize(17, 17));
    for (auto *button : {home, notes, bookmarks}) {
        button->setObjectName("navItem");
        side->addWidget(button);
    }
    connect(home, &QPushButton::clicked, this, [this] { addTab(); });
    connect(notes, &QPushButton::clicked, this, &MainWindow::showNotesManager);
    connect(bookmarks, &QPushButton::clicked, this, &MainWindow::showBookmarksManager);
    auto *history = new QPushButton("History", sidebarContent);
    history->setIcon(makeSidebarIcon("history"));
    history->setIconSize(QSize(17, 17));
    history->setObjectName("navItem");
    side->insertWidget(side->indexOf(home) + 3, history);
    connect(history, &QPushButton::clicked, this, &MainWindow::showHistoryManager);
    auto *downloads = new QPushButton("Downloads", sidebarContent);
    downloads->setIcon(makeSidebarIcon("download"));
    downloads->setIconSize(QSize(17, 17));
    downloads->setObjectName("navItem");
    side->addWidget(downloads);
    connect(downloads, &QPushButton::clicked, this, &MainWindow::showDownloadsManager);
    auto *import = new QPushButton("Import browser data", sidebarContent);
    import->setIcon(makeSidebarIcon("import"));
    import->setIconSize(QSize(17, 17));
    import->setObjectName("navItem");
    side->addWidget(import);
    connect(import, &QPushButton::clicked, this, &MainWindow::importBrowserData);
    auto *permissions = new QPushButton("Site permissions", sidebarContent);
    permissions->setIcon(makeSidebarIcon("shield"));
    permissions->setIconSize(QSize(17, 17));
    permissions->setObjectName("navItem");
    side->addWidget(permissions);
    connect(permissions, &QPushButton::clicked, this, &MainWindow::manageSitePermissions);
    side->addStretch();

    auto *theme = new QPushButton("Toggle appearance", sidebarContent);
    theme->setIcon(makeSidebarIcon("appearance"));
    theme->setIconSize(QSize(17, 17));
    theme->setObjectName("navItem");
    connect(theme, &QPushButton::clicked, this, [this] {
        const QStringList modes = {"Dark", "Light", "System"};
        const int current = modes.indexOf(m_themeMode);
        setThemeMode(modes[(current + 1) % modes.size()]);
    });
    auto *homeSettings = new QPushButton("Customize home", sidebarContent);
    homeSettings->setIcon(makeSidebarIcon("sparkles"));
    homeSettings->setIconSize(QSize(17, 17));
    homeSettings->setObjectName("navItem");
    side->addWidget(homeSettings);
    connect(homeSettings, &QPushButton::clicked, this, &MainWindow::customizeHomePage);
    auto *browserSettings = new QPushButton("Browser settings", sidebarContent);
    browserSettings->setIcon(makeSidebarIcon("settings"));
    browserSettings->setIconSize(QSize(17, 17));
    browserSettings->setObjectName("navItem");
    side->addWidget(browserSettings);
    connect(browserSettings, &QPushButton::clicked, this, &MainWindow::manageBrowserSettings);
    auto *privacy = new QPushButton("Privacy settings", sidebarContent);
    privacy->setIcon(makeSidebarIcon("privacy"));
    privacy->setIconSize(QSize(17, 17));
    privacy->setObjectName("navItem");
    side->addWidget(privacy);
    connect(privacy, &QPushButton::clicked, this, &MainWindow::showPrivacySettings);
    auto *help = new QPushButton("Replay introduction", sidebarContent);
    help->setIcon(makeSidebarIcon("help"));
    help->setIconSize(QSize(17, 17));
    help->setObjectName("navItem");
    side->addWidget(help);
    connect(help, &QPushButton::clicked, this, [this] { showFirstRunTutorial(true); });
    side->addWidget(theme);

    auto *content = new QWidget(body);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(12, 10, 12, 0);
    contentLayout->setSpacing(8);

    auto *toolbar = new QWidget(content);
    auto *bar = new QHBoxLayout(toolbar);
    bar->setContentsMargins(0, 0, 0, 0);
    bar->setSpacing(7);

    auto makeTool = [toolbar, bar](const QString &glyph, const QString &name) {
        auto *button = new QToolButton(toolbar);
        button->setIcon(makeSidebarIcon(glyph));
        button->setIconSize(QSize(18, 18));
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        button->setObjectName(name);
        button->setToolTip(glyph.left(1).toUpper() + glyph.mid(1));
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(36, 34);
        bar->addWidget(button);
        return button;
    };
    auto *sidebarToggle = makeTool("sidebar", "chromeButton");
    auto *back = makeTool("back", "chromeButton");
    auto *forward = makeTool("forward", "chromeButton");
    auto *reload = makeTool("reload", "chromeButton");
    m_securityIndicator = makeTool("shield", "securityIndicator");
    m_securityIndicator->setToolTip("Connection security");
    connect(m_securityIndicator, &QToolButton::clicked, this, [this] {
        QWebEngineView *view = currentView();
        if (!view) return;
        const QUrl url = view->url();
        if (url.scheme() == "https") {
            QMessageBox::information(this, "Secure connection",
                url.host() + " uses HTTPS. Traffic is encrypted between ARCANE and the website. "
                "HTTPS does not guarantee that a website itself is trustworthy.");
        } else if (url.scheme() == "http") {
            QMessageBox::warning(this, "Not secure",
                url.host() + " uses HTTP. Traffic is not encrypted in transit.");
        } else {
            QMessageBox::information(this, "ARCANE page",
                "This is an internal ARCANE page, not an external website.");
        }
    });
    m_address = new QLineEdit(toolbar);
    m_address->setObjectName("addressBar");
    m_address->setPlaceholderText(QString("Search %1 or enter an address").arg(m_searchEngine));
    m_address->setClearButtonEnabled(true);
    bar->addWidget(m_address, 1);
    auto *split = makeTool("split", "chromeButton");
    split->setToolTip("Toggle Split View (Ctrl+Shift+\\)");
    connect(split, &QToolButton::clicked, this, &MainWindow::toggleSplitView);
    auto *privateTab = makeTool("private", "chromeButton");
    privateTab->setToolTip("New private tab");
    connect(privateTab, &QToolButton::clicked, this, &MainWindow::addPrivateTab);
    auto *newTab = makeTool("new", "chromeButton");
    connect(sidebarToggle, &QToolButton::clicked, this, &MainWindow::toggleSidebar);
    connect(back, &QToolButton::clicked, this, [this] { if (currentView()) currentView()->back(); });
    connect(forward, &QToolButton::clicked, this, [this] { if (currentView()) currentView()->forward(); });
    connect(reload, &QToolButton::clicked, this, [this] { if (currentView()) currentView()->reload(); });
    connect(newTab, &QToolButton::clicked, this, [this] { addTab(); });
    connect(m_address, &QLineEdit::returnPressed, this, &MainWindow::navigateCurrentTab);
    contentLayout->addWidget(toolbar);

    m_contentStack = new QStackedWidget(content);
    m_tabs = new QTabWidget(m_contentStack);
    m_tabs->setObjectName("browserTabs");
    m_tabs->setDocumentMode(true);
    m_tabs->setMovable(true);
    m_tabs->setTabsClosable(true);
    m_tabs->tabBar()->setExpanding(false);
    m_tabs->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tabs->tabBar(), &QWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        QTabBar *bar = m_tabs->tabBar();
        const int index = bar->tabAt(position);
        if (index < 0) return;
        QWidget *page = m_tabs->widget(index);
        if (!page) return;
        QMenu menu(this);
        QAction *pinAction = menu.addAction(page->property("pinned").toBool() ? "Unpin tab" : "Pin tab");
        QAction *duplicateAction = menu.addAction("Duplicate tab");
        QAction *closeOthersAction = menu.addAction("Close other tabs");
        QAction *chosen = menu.exec(bar->mapToGlobal(position));
        if (chosen == pinAction) {
            const bool pinned = !page->property("pinned").toBool();
            page->setProperty("pinned", pinned);
            const auto views = page->findChildren<QWebEngineView *>();
            const QString title = page->property("tabTitle").toString().isEmpty()
                ? QString("New tab") : page->property("tabTitle").toString();
            const QString prefix = (pinned ? "◆ " : "") +
                (page->property("privateMode").toBool() ? QString("◉ ") : QString());
            m_tabs->setTabText(index, prefix + title);
            int pinnedOthers = 0;
            for (int i = 0; i < m_tabs->count(); ++i)
                if (i != index && m_tabs->widget(i)->property("pinned").toBool()) ++pinnedOthers;
            bar->moveTab(index, qMin(pinnedOthers, m_tabs->count() - 1));
        } else if (chosen == duplicateAction) {
            const auto views = page->findChildren<QWebEngineView *>();
            if (!views.isEmpty()) {
                const QString workspace = page->property("workspace").toString();
                const bool privateMode = page->property("privateMode").toBool();
                const QUrl url = views.first()->url();
                if (!workspace.isEmpty() && m_workspaceSelector->currentText() != workspace) {
                    if (m_workspaceSelector->findText(workspace) < 0)
                        m_workspaceSelector->addItem(workspace);
                    m_workspaceSelector->setCurrentText(workspace);
                }
                addTab(url, privateMode);
            }
        } else if (chosen == closeOthersAction) {
            const QString retainedWorkspace = page->property("workspace").toString();
            for (int i = m_tabs->count() - 1; i >= 0; --i)
                if (i != index) {
                    QWidget *other = m_tabs->widget(i);
                    if (other && other->property("workspace").toString() != retainedWorkspace) continue;
                    const auto views = other ? other->findChildren<QWebEngineView *>() : QList<QWebEngineView *>();
                    if (views.isEmpty()) continue;
                    if (!other->property("privateMode").toBool()) {
                        m_closedTabs.prepend(qMakePair(views.first()->url(), m_tabs->tabText(i)));
                        if (m_closedTabs.size() > 10) m_closedTabs.removeLast();
                    }
                    m_tabs->removeTab(i);
                    if (other) other->deleteLater();
                }
            cleanupPrivateSession();
            applyMemoryPolicy();
        }
    });
    connect(m_tabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        QWidget *page = m_tabs->widget(index);
        const auto views = page ? page->findChildren<QWebEngineView *>() : QList<QWebEngineView *>();
        if (views.isEmpty()) return;
        if (!page->property("privateMode").toBool()) {
            m_closedTabs.prepend(qMakePair(views.first()->url(), m_tabs->tabText(index)));
            if (m_closedTabs.size() > 10) m_closedTabs.removeLast();
        }
        m_tabs->removeTab(index);
        if (page) page->deleteLater();
        cleanupPrivateSession();
        if (m_tabs->count() == 0) addTab();
    });
    m_tabs->tabBar()->hide();
    connect(m_tabs, &QTabWidget::currentChanged, this, [this] { updateAddressBar(); applyMemoryPolicy(); syncSidebarTabs(); });
    connect(m_workspaceSelector, &QComboBox::currentTextChanged, this, [this](const QString &name) { switchWorkspace(name); syncSidebarTabs(); });
    m_contentStack->addWidget(m_tabs);
    m_notesPage = new QWidget(m_contentStack);
    m_contentStack->addWidget(m_notesPage);
    m_settingsPage = new QWidget(m_contentStack);
    m_contentStack->addWidget(m_settingsPage);
    m_tutorialPage = new QWidget(m_contentStack);
    m_contentStack->addWidget(m_tutorialPage);
    contentLayout->addWidget(m_contentStack, 1);
    buildNotesWorkspace(m_notesPage);
    buildSettingsWorkspace(m_settingsPage);
    buildTutorialWorkspace(m_tutorialPage);

    bodyLayout->addWidget(m_sidebar);
    bodyLayout->addWidget(content, 1);
    root->addWidget(body, 1);
    setCentralWidget(m_central);

    auto shortcut = [this](const QKeySequence &sequence, auto callback) {
        auto *key = new QShortcut(sequence, this);
        connect(key, &QShortcut::activated, this, callback);
    };
    shortcut(QKeySequence("Ctrl+T"), [this] { addTab(); });
    shortcut(QKeySequence("Ctrl+Shift+N"), [this] { addPrivateTab(); });
    shortcut(QKeySequence("Ctrl+Shift+S"), [this] { toggleSplitView(); });
    shortcut(QKeySequence("Ctrl+W"), [this] { closeCurrentTab(); });
    shortcut(QKeySequence("Ctrl+L"), [this] { m_address->setFocus(); m_address->selectAll(); });
    shortcut(QKeySequence("Ctrl+R"), [this] { if (currentView()) currentView()->reload(); });
    shortcut(QKeySequence("Alt+Left"), [this] { if (currentView()) currentView()->back(); });
    shortcut(QKeySequence("Alt+Right"), [this] { if (currentView()) currentView()->forward(); });
    shortcut(QKeySequence("Ctrl+Shift+T"), [this] { reopenLastClosedTab(); });
    shortcut(QKeySequence("Ctrl+Tab"), [this] { m_tabs->setCurrentIndex((m_tabs->currentIndex() + 1) % m_tabs->count()); });
    shortcut(QKeySequence("Ctrl+Shift+Tab"), [this] { m_tabs->setCurrentIndex((m_tabs->currentIndex() - 1 + m_tabs->count()) % m_tabs->count()); });
    shortcut(QKeySequence("Ctrl+1"), [this] { if (m_tabs->count() > 0) m_tabs->setCurrentIndex(0); });
    shortcut(QKeySequence("Ctrl+9"), [this] { if (m_tabs->count() > 0) m_tabs->setCurrentIndex(m_tabs->count() - 1); });
}


void MainWindow::closeCurrentTab()
{
    const int index = m_tabs->currentIndex();
    if (index < 0) return;
    QWidget *page = m_tabs->widget(index);
    const auto views = page ? page->findChildren<QWebEngineView *>() : QList<QWebEngineView *>();
    if (views.isEmpty()) return;
    if (!page->property("privateMode").toBool()) {
        m_closedTabs.prepend(qMakePair(views.first()->url(), m_tabs->tabText(index)));
        if (m_closedTabs.size() > 10) m_closedTabs.removeLast();
    }
    m_tabs->removeTab(index);
    if (page) page->deleteLater();
    cleanupPrivateSession();
    if (m_tabs->count() == 0) addTab();
}

void MainWindow::reopenLastClosedTab()
{
    if (m_closedTabs.isEmpty()) return;
    const auto closed = m_closedTabs.takeFirst();
    addTab(closed.first);
}

QWebEngineView *MainWindow::currentView() const
{
    QWidget *page = m_tabs->currentWidget();
    if (!page) return nullptr;
    QWidget *focus = QApplication::focusWidget();
    for (QWidget *widget = focus; widget && widget != page; widget = widget->parentWidget()) {
        if (auto *view = qobject_cast<QWebEngineView *>(widget)) return view;
    }
    const auto views = page->findChildren<QWebEngineView *>();
    return views.isEmpty() ? nullptr : views.first();
}



void MainWindow::saveSession()
{
    QVariantList session;
    for (int i = 0; i < m_tabs->count(); ++i) {
        QWidget *tab = m_tabs->widget(i);
        if (!tab || tab->property("privateMode").toBool()) continue;
        const auto views = tab->findChildren<QWebEngineView *>();
        if (views.isEmpty()) continue;
        const QUrl url = views.first()->url();
        if (!url.isValid() || url.scheme() == "arcane") continue;
        const QString secondaryUrl = views.size() > 1 ? views.last()->url().toString() : QString();
        session.append(QVariantMap{
            {"url", url.toString()}, {"secondaryUrl", secondaryUrl},
            {"workspace", tab->property("workspace").toString()},
            {"pinned", tab->property("pinned").toBool()}, {"tabIndex", i}
        });
    }
    QSettings settings;
    settings.setValue("browser/sessionTabs", session);
    settings.setValue("browser/sessionWorkspace", m_currentWorkspace);
    settings.setValue("browser/sessionActiveTab", m_tabs->currentIndex());
}

bool MainWindow::restoreSession()
{
    QSettings settings;
    const QVariantList session = settings.value("browser/sessionTabs").toList();
    if (session.isEmpty()) return false;
    const QString restoreWorkspace = settings.value("browser/sessionWorkspace", m_currentWorkspace).toString();
    for (const QVariant &item : session) {
        const QVariantMap tab = item.toMap();
        const QString workspace = tab.value("workspace", "Personal").toString();
        const QUrl url(tab.value("url").toString());
        if (!url.isValid() || (url.scheme() != "http" && url.scheme() != "https")) continue;
        m_currentWorkspace = workspace;
        if (m_workspaceSelector->findText(workspace) < 0) {
            m_workspaceSelector->addItem(workspace);
            QStringList names = settings.value("browser/workspaces").toStringList();
            if (!names.contains(workspace)) {
                names.append(workspace);
                settings.setValue("browser/workspaces", names);
            }
        }
        addTab(url);
        const QString secondaryUrl = tab.value("secondaryUrl").toString();
        if (!secondaryUrl.isEmpty()) {
            toggleSplitView();
            const auto restoredViews = m_tabs->currentWidget()->findChildren<QWebEngineView *>();
            if (restoredViews.size() > 1) {
                const QUrl secondary(secondaryUrl);
                if (secondary.isValid() && (secondary.scheme() == "http" || secondary.scheme() == "https"))
                    restoredViews.last()->setUrl(secondary);
            }
        }
        if (tab.value("pinned").toBool()) {
            QWidget *restored = m_tabs->currentWidget();
            if (restored) {
                restored->setProperty("pinned", true);
                m_tabs->setTabText(m_tabs->currentIndex(), "◆ " + m_tabs->tabText(m_tabs->currentIndex()));
                m_tabs->tabBar()->moveTab(m_tabs->currentIndex(), 0);
            }
        }
    }
    m_currentWorkspace = restoreWorkspace;
    if (m_workspaceSelector->findText(restoreWorkspace) < 0)
        m_workspaceSelector->addItem(restoreWorkspace);
    m_workspaceSelector->setCurrentText(restoreWorkspace);
    switchWorkspace(restoreWorkspace);
    const int activeTab = settings.value("browser/sessionActiveTab", m_tabs->count() - 1).toInt();
    if (activeTab >= 0 && activeTab < m_tabs->count()) m_tabs->setCurrentIndex(activeTab);
    return m_tabs->count() > 0;
}

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
#ifdef Q_OS_WIN
    if (eventType == "windows_generic_MSG" || eventType == "windows_dispatcher_MSG") {
        auto *msg = static_cast<MSG *>(message);
        if (msg && msg->message == WM_NCHITTEST) {
            RECT rect{};
            const HWND hwnd = reinterpret_cast<HWND>(winId());
            if (GetWindowRect(hwnd, &rect)) {
                const int border = GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
                const int x = GET_X_LPARAM(msg->lParam);
                const int y = GET_Y_LPARAM(msg->lParam);
                const bool left = x >= rect.left && x < rect.left + border;
                const bool right = x < rect.right && x >= rect.right - border;
                const bool top = y >= rect.top && y < rect.top + border;
                const bool bottom = y < rect.bottom && y >= rect.bottom - border;
                if (top && left) *result = HTTOPLEFT;
                else if (top && right) *result = HTTOPRIGHT;
                else if (bottom && left) *result = HTBOTTOMLEFT;
                else if (bottom && right) *result = HTBOTTOMRIGHT;
                else if (left) *result = HTLEFT;
                else if (right) *result = HTRIGHT;
                else if (top) *result = HTTOP;
                else if (bottom) *result = HTBOTTOM;
                else return QMainWindow::nativeEvent(eventType, message, result);
                return true;
            }
        }
    }
#endif
    return QMainWindow::nativeEvent(eventType, message, result);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSession();
    QMainWindow::closeEvent(event);
}


void MainWindow::handleDesktopMediaRequest(const QWebEngineDesktopMediaRequest &request)
{
    QDialog dialog(this);
    dialog.setWindowTitle("Choose what to share");
    dialog.resize(560, 420);
    auto *layout = new QVBoxLayout(&dialog);
    auto *tabs = new QTabWidget(&dialog);
    auto *screens = new QListView(tabs);
    auto *windows = new QListView(tabs);
    screens->setModel(request.screensModel());
    windows->setModel(request.windowsModel());
    tabs->addTab(screens, "Entire screen");
    tabs->addTab(windows, "Application window");
    auto *notice = new QLabel(
        "Only the screen or window you select will be shared with this website. You can stop sharing from the website or browser.",
        &dialog);
    notice->setWordWrap(true);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText("Share selected source");
    layout->addWidget(notice);
    layout->addWidget(tabs, 1);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) {
        request.cancel();
        return;
    }
    const QModelIndex selected = tabs->currentIndex() == 0
        ? screens->currentIndex() : windows->currentIndex();
    if (!selected.isValid()) {
        request.cancel();
        return;
    }
    if (tabs->currentIndex() == 0) request.selectScreen(selected);
    else request.selectWindow(selected);
}

void MainWindow::handleFullScreenRequest(QWebEngineFullScreenRequest request)
{
    if (!request.toggleOn()) {
        request.accept();
        showNormal();
        return;
    }
    const QString origin = request.origin().host();
    const auto answer = QMessageBox::question(this, "Enter full screen",
        (origin.isEmpty() ? QString("This website") : origin) +
        " is requesting full-screen mode. Allow it?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes) {
        request.accept();
        showFullScreen();
    } else {
        request.reject();
    }
}

void MainWindow::handleNewWindowRequest(QWebEngineNewWindowRequest &request, QWidget *sourceTab)
{
    // Ignore script-created popups without a direct user gesture.
    if (!request.isUserInitiated() || !sourceTab) return;
    const QUrl target = request.requestedUrl();
    if (!target.isValid() ||
        (target.scheme() != "http" && target.scheme() != "https" && target.scheme() != "about"))
        return;
    const QString workspace = sourceTab->property("workspace").toString();
    if (!workspace.isEmpty() && m_workspaceSelector->currentText() != workspace)
        m_workspaceSelector->setCurrentText(workspace);
    addTab(QUrl("arcane://newtab"), sourceTab->property("privateMode").toBool());
    if (QWebEngineView *destination = currentView())
        request.openIn(destination->page());
}

void MainWindow::cleanupPrivateSession()
{
    if (!m_privateProfile) return;
    for (int i = 0; i < m_tabs->count(); ++i) {
        QWidget *tab = m_tabs->widget(i);
        if (tab && tab->property("privateMode").toBool()) return;
    }
    QWebEngineProfile *profile = m_privateProfile;
    m_privateProfile = nullptr;
    delete m_privateRequestBlocker;
    m_privateRequestBlocker = nullptr;
    profile->cookieStore()->deleteAllCookies();
    profile->clearHttpCache();
    profile->deleteLater();
}

void MainWindow::applyMemoryPolicy()
{
    if (!m_tabs) return;
    for (int i = 0; i < m_tabs->count(); ++i) {
        QWidget *tab = m_tabs->widget(i);
        if (!tab) continue;
        const auto views = tab->findChildren<QWebEngineView *>();
        for (QWebEngineView *view : views) {
            if (!view || !view->page()) continue;
            // Keep every pane in the selected tab active (including both Split
            // View panes). Freeze only pages belonging to background tabs.
            const bool selectedTab = (i == m_tabs->currentIndex());
            // Qt's recommendation protects audible/media pages from being
            // frozen while a call or playback is active in a background tab.
            const bool mediaNeedsPage =
                view->page()->recommendedState() == QWebEnginePage::LifecycleState::Active;
            const auto target = (selectedTab || mediaNeedsPage)
                ? QWebEnginePage::LifecycleState::Active
                : QWebEnginePage::LifecycleState::Frozen;
            if (view->page()->lifecycleState() != target)
                view->page()->setLifecycleState(target);
        }
    }
}

void MainWindow::toggleSplitView()
{
    QWidget *page = m_tabs->currentWidget();
    if (!page) return;
    auto *layout = qobject_cast<QHBoxLayout *>(page->layout());
    if (!layout) return;

    auto views = page->findChildren<QWebEngineView *>();
    if (views.size() > 1) {
        QWebEngineView *secondary = views.last();
        layout->removeWidget(secondary);
        secondary->deleteLater();
        if (auto *separator = page->findChild<QFrame *>("splitDivider"))
            separator->deleteLater();
        applyMemoryPolicy();
        statusBar()->showMessage("Split View closed", 1800);
        return;
    }

    QWebEngineView *primary = views.isEmpty() ? nullptr : views.first();
    if (!primary) return;
    auto *divider = new QFrame(page);
    divider->setObjectName("splitDivider");
    divider->setFrameShape(QFrame::VLine);
    divider->setFixedWidth(1);
    auto *secondary = new QWebEngineView(page);
    if (page->property("privateMode").toBool()) {
        if (!m_privateProfile) {
            m_privateProfile = new QWebEngineProfile(this);
            m_privateRequestBlocker = new BasicRequestBlocker(m_privateProfile);
            m_privateRequestBlocker->setEnabled(QSettings().value("privacy/adBlockingEnabled", true).toBool());
            m_privateRequestBlocker->setUserAllowedHosts(QSettings().value("privacy/allowedHosts").toStringList());
            if (!m_filterCache.isEmpty()) m_privateRequestBlocker->replaceFilterList(m_filterCache);
            m_privateProfile->setUrlRequestInterceptor(m_privateRequestBlocker);
            connect(m_privateProfile, &QWebEngineProfile::downloadRequested, this,
                [this](QWebEngineDownloadRequest *download) { handleDownload(download, true); });
        }
        secondary->setPage(new QWebEnginePage(m_privateProfile, secondary));
    } else {
        secondary->setPage(new QWebEnginePage(m_regularProfile, secondary));
    }
    applySecureWebSettings(secondary);
    connect(secondary->page(), &QWebEnginePage::fullScreenRequested, this,
        [this](QWebEngineFullScreenRequest request) { handleFullScreenRequest(request); });
    connect(secondary->page(), &QWebEnginePage::desktopMediaRequested, this,
        [this](const QWebEngineDesktopMediaRequest &request) { handleDesktopMediaRequest(request); });
    connect(secondary->page(), &QWebEnginePage::newWindowRequested, this,
        [this, page](QWebEngineNewWindowRequest &request) { handleNewWindowRequest(request, page); });
    connect(secondary->page(), &QWebEnginePage::featurePermissionRequested, this,
        [this, page, webPage = secondary->page()](const QUrl &origin, QWebEnginePage::Feature feature) {
            QString featureName = "this capability";
            switch (feature) {
            case QWebEnginePage::Geolocation: featureName = "your location"; break;
            case QWebEnginePage::MediaAudioCapture: featureName = "your microphone"; break;
            case QWebEnginePage::MediaVideoCapture: featureName = "your camera"; break;
            case QWebEnginePage::MediaAudioVideoCapture: featureName = "your camera and microphone"; break;
            case QWebEnginePage::DesktopVideoCapture: featureName = "screen sharing"; break;
            case QWebEnginePage::DesktopAudioVideoCapture: featureName = "screen and system-audio sharing"; break;
            case QWebEnginePage::Notifications: featureName = "notifications"; break;
            default: break;
            }
            QSettings permissionSettings;
            const QString decisionKey = "sitePermissions/" + origin.toString(QUrl::FullyEncoded) +
                "/" + QString::number(static_cast<int>(feature));
            const bool privateMode = page->property("privateMode").toBool();
            bool granted = false;
            if (!privateMode && permissionSettings.contains(decisionKey)) {
                granted = permissionSettings.value(decisionKey).toBool();
            } else {
                QMessageBox prompt(QMessageBox::Question, "Website permission",
                    origin.host() + " wants to access " + featureName + ".",
                    QMessageBox::NoButton, this);
                auto *allow = prompt.addButton("Allow", QMessageBox::AcceptRole);
                prompt.addButton("Block", QMessageBox::RejectRole);
                prompt.exec();
                granted = prompt.clickedButton() == allow;
                if (!privateMode) permissionSettings.setValue(decisionKey, granted);
            }
            webPage->setFeaturePermission(origin, feature,
                granted ? QWebEnginePage::PermissionGrantedByUser : QWebEnginePage::PermissionDeniedByUser);
        });
    secondary->setObjectName("splitSecondary");
    secondary->setUrl(primary->url().isEmpty() ? QUrl("https://www.google.com") : primary->url());
    connect(secondary, &QWebEngineView::urlChanged, this, [this, secondary, page](const QUrl &url) {
        if (secondary == currentView()) updateAddressBar();
        recordHistory(url, secondary->title(), page->property("privateMode").toBool());
    });
    connect(secondary, &QWebEngineView::loadProgress, this, [this, secondary](int progress) {
        if (secondary == currentView() && progress == 100) updateAddressBar();
    });
    layout->addWidget(divider);
    layout->addWidget(secondary, 1);
    applyMemoryPolicy();
    auto *effect = new QGraphicsOpacityEffect(secondary);
    secondary->setGraphicsEffect(effect);
    auto *fade = new QPropertyAnimation(effect, "opacity", secondary);
    fade->setDuration(300);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
    statusBar()->showMessage("Split View enabled · click either pane to browse independently", 2600);
}

void MainWindow::addPrivateTab()
{
    addTab(QUrl("arcane://newtab"), true);
    statusBar()->showMessage("Private session · history and cookies are not written to disk", 3500);
}

void MainWindow::addTab(const QUrl &url, bool privateMode)
{
    auto *page = new QWidget(m_tabs);
    auto *pageLayout = new QHBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);
    page->setProperty("privateMode", privateMode);
    page->setProperty("workspace", m_currentWorkspace);
    page->setProperty("tabTitle", "New tab");
    page->setProperty("pinned", false);
    auto *view = new QWebEngineView(page);
    if (privateMode) {
        if (!m_privateProfile) {
            m_privateProfile = new QWebEngineProfile(this); // Off-the-record profile.
            m_privateRequestBlocker = new BasicRequestBlocker(m_privateProfile);
            m_privateRequestBlocker->setEnabled(QSettings().value("privacy/adBlockingEnabled", true).toBool());
            m_privateRequestBlocker->setUserAllowedHosts(QSettings().value("privacy/allowedHosts").toStringList());
            if (!m_filterCache.isEmpty()) m_privateRequestBlocker->replaceFilterList(m_filterCache);
            m_privateProfile->setUrlRequestInterceptor(m_privateRequestBlocker);
            connect(m_privateProfile, &QWebEngineProfile::downloadRequested, this,
                [this](QWebEngineDownloadRequest *download) { handleDownload(download, true); });
        }
        view->setPage(new QWebEnginePage(m_privateProfile, view));
    } else {
        view->setPage(new QWebEnginePage(m_regularProfile, view));
    }
    applySecureWebSettings(view);
    connect(view->page(), &QWebEnginePage::fullScreenRequested, this,
        [this](QWebEngineFullScreenRequest request) { handleFullScreenRequest(request); });
    connect(view->page(), &QWebEnginePage::desktopMediaRequested, this,
        [this](const QWebEngineDesktopMediaRequest &request) { handleDesktopMediaRequest(request); });
    connect(view->page(), &QWebEnginePage::newWindowRequested, this,
        [this, page](QWebEngineNewWindowRequest &request) { handleNewWindowRequest(request, page); });
    connect(view->page(), &QWebEnginePage::featurePermissionRequested, this,
        [this, page, webPage = view->page()](const QUrl &origin, QWebEnginePage::Feature feature) {
            QString featureName = "this capability";
            switch (feature) {
            case QWebEnginePage::Geolocation: featureName = "your location"; break;
            case QWebEnginePage::MediaAudioCapture: featureName = "your microphone"; break;
            case QWebEnginePage::MediaVideoCapture: featureName = "your camera"; break;
            case QWebEnginePage::MediaAudioVideoCapture: featureName = "your camera and microphone"; break;
            case QWebEnginePage::DesktopVideoCapture: featureName = "screen sharing"; break;
            case QWebEnginePage::DesktopAudioVideoCapture: featureName = "screen and system-audio sharing"; break;
            case QWebEnginePage::Notifications: featureName = "notifications"; break;
            default: break;
            }
            QSettings permissionSettings;
            const QString decisionKey = "sitePermissions/" + origin.toString(QUrl::FullyEncoded) +
                "/" + QString::number(static_cast<int>(feature));
            const bool privateMode = page->property("privateMode").toBool();
            bool granted = false;
            if (!privateMode && permissionSettings.contains(decisionKey)) {
                granted = permissionSettings.value(decisionKey).toBool();
            } else {
                QMessageBox prompt(QMessageBox::Question, "Website permission",
                    origin.host() + " wants to access " + featureName + ".",
                    QMessageBox::NoButton, this);
                auto *allow = prompt.addButton("Allow", QMessageBox::AcceptRole);
                prompt.addButton("Block", QMessageBox::RejectRole);
                prompt.exec();
                granted = prompt.clickedButton() == allow;
                if (!privateMode) permissionSettings.setValue(decisionKey, granted);
            }
            webPage->setFeaturePermission(origin, feature,
                granted ? QWebEnginePage::PermissionGrantedByUser : QWebEnginePage::PermissionDeniedByUser);
        });
    pageLayout->addWidget(view, 1);
    connect(view, &QWebEngineView::titleChanged, this, [this, view](const QString &title) {
        const int index = m_tabs->indexOf(view->parentWidget());
        if (index >= 0 && view->url().scheme() != "arcane")
            recordHistory(view->url(), title, view->parentWidget()->property("privateMode").toBool());
        if (index >= 0) {
            const bool isPrivate = view->parentWidget()->property("privateMode").toBool();
            const QString tabTitle = title.isEmpty() ? QString("New tab") : title.left(20);
            view->parentWidget()->setProperty("tabTitle", tabTitle);
            const QString prefix = (view->parentWidget()->property("pinned").toBool() ? "◆ " : "") +
                (isPrivate ? QString("◉ ") : QString());
            m_tabs->setTabText(index, prefix + tabTitle);
            syncSidebarTabs();
        }
    });
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &url) {
        if (view == currentView()) updateAddressBar();
        if (url.isValid() && !url.scheme().isEmpty())
            recordHistory(url, view->title(), view->parentWidget()->property("privateMode").toBool());
    });
    connect(view, &QWebEngineView::loadProgress, this, [this, view](int progress) {
        if (view == currentView() && progress == 100) updateAddressBar();
    });

    const int index = m_tabs->addTab(page, privateMode ? "◉ Private" : "New tab");
    m_tabs->tabBar()->setTabVisible(index, true);
    m_tabs->setCurrentIndex(index);
    if (m_contentStack && m_contentStack->currentWidget() != m_tabs)
        m_contentStack->setCurrentWidget(m_tabs);
    syncSidebarTabs();
    if (url.scheme() == "arcane") {
        view->setHtml(newTabHtml(m_darkTheme, m_searchEngine), QUrl("arcane://newtab"));
    } else {
        view->setUrl(url);
    }

    auto *effect = new QGraphicsOpacityEffect(view);
    view->setGraphicsEffect(effect);
    auto *fade = new QPropertyAnimation(effect, "opacity", view);
    fade->setDuration(260);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->setStartValue(0.72);
    fade->setEndValue(1.0);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
    m_address->setFocus();
    m_address->selectAll();
    applyMemoryPolicy();
}

QUrl MainWindow::resolveInput(const QString &input) const
{
    const QString value = input.trimmed();
    if (value.isEmpty()) return QUrl("arcane://newtab");
    const QUrl candidate = QUrl::fromUserInput(value);
    if ((value.contains('.') || value.startsWith("http://") || value.startsWith("https://")) &&
        !value.contains(' ') && candidate.isValid())
        return candidate;
    QString endpoint = "https://www.google.com/search";
    if (m_searchEngine == "Bing") endpoint = "https://www.bing.com/search";
    else if (m_searchEngine == "DuckDuckGo") endpoint = "https://duckduckgo.com/";
    else if (m_searchEngine == "Brave Search") endpoint = "https://search.brave.com/search";
    QUrl search(endpoint);
    QUrlQuery query;
    query.addQueryItem("q", value);
    search.setQuery(query);
    return search;
}

void MainWindow::navigateCurrentTab()
{
    if (currentView()) currentView()->setUrl(resolveInput(m_address->text()));
}

void MainWindow::updateAddressBar()
{
    if (!currentView()) return;
    const QUrl url = currentView()->url();
    m_address->setText(url.scheme() == "arcane" ? QString() : url.toDisplayString());
    if (m_securityIndicator) {
        const bool secure = url.scheme() == "https";
        const bool plainHttp = url.scheme() == "http";
        m_securityIndicator->setIcon(makeSidebarIcon(
            secure ? "shield" : (plainHttp ? "warning" : "page")));
        m_securityIndicator->setToolTip(secure
            ? "HTTPS connection — traffic is encrypted"
            : (plainHttp ? "Not secure — HTTP traffic is unencrypted" : "Internal ARCANE page"));
    }
}

void MainWindow::setTheme(bool dark)
{
    m_darkTheme = dark;
    ThemeDefinition theme = ThemeManager::load(m_currentWorkspace);
    QSettings settings;
    const QString workspaceKey = "themes/workspaces/" + QString::fromLatin1(QUrl::toPercentEncoding(m_currentWorkspace));
    if (!settings.contains(workspaceKey) && settings.contains("appearance/mode"))
        theme.appearance = m_themeMode;
    const ThemePalette colors = ThemeManager::palette(theme, dark);
    const QString window = colors.window;
    const QString sidebar = colors.sidebar;
    const QString surface = colors.surface;
    const QString raised = colors.raised;
    const QString text = colors.text;
    const QString muted = colors.muted;
    const QString hover = colors.hover;
    const QString selected = colors.selected;
    const QString border = colors.border;
    const QString accent = colors.accent;

    QString grainUrl;
    if (theme.grain > 0) {
        const QString textureDir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
            .filePath("Theme");
        QDir().mkpath(textureDir);
        const QString texturePath = QDir(textureDir).filePath("grain.png");
        QImage texture(64, 64, QImage::Format_ARGB32);
        const int alpha = qBound(0, theme.grain * 2, 24);
        for (int y = 0; y < texture.height(); ++y) {
            for (int x = 0; x < texture.width(); ++x) {
                const int value = QRandomGenerator::global()->bounded(110, 246);
                texture.setPixelColor(x, y, QColor(value, value, value, alpha));
            }
        }
        texture.save(texturePath, "PNG");
        grainUrl = QUrl::fromLocalFile(texturePath).toString();
    }

    QString sheet = QString(R"(
QMainWindow,QWidget{background:%1;color:%5;font-family:'Segoe UI Variable','Segoe UI';font-size:13px}
#windowTitleBar{background:%2;border-bottom:1px solid %9}
#windowTitleIcon{background:transparent}
#windowTitleBrand{background:transparent;color:%5;font-size:11px;font-weight:750;letter-spacing:2px}
QToolButton#windowMinimize,QToolButton#windowMaximize,QToolButton#windowClose{background:transparent;color:%4;border:0;border-radius:7px;padding:0}
QToolButton#windowMinimize:hover,QToolButton#windowMaximize:hover{background:%7;color:%5}
QToolButton#windowClose:hover{background:#d94b55;color:white}
#sidebar{background:%2;border-right:1px solid %9}
QScrollArea#sidebarScroll{background:transparent;border:0}
QScrollArea#sidebarScroll QWidget#sidebarContent{background:transparent}
#brand{font-size:14px;font-weight:750;letter-spacing:2px;padding:6px 5px 9px;text-align:left;background:transparent;color:%5}
#brand:hover{background:transparent}
#sideAction{background:%7;border:1px solid %9;border-radius:11px;font-weight:650;padding:10px 12px;color:%5}
#sideAction:hover{background:%8;border-color:%10}
#sectionLabel{background:transparent;border:0;color:%4;font-size:9px;font-weight:750;letter-spacing:1.7px;padding:12px 8px 4px}
#favoritePanel{background:transparent}
QToolButton#favoriteItem{background:%3;border:1px solid %9;border-radius:11px;color:%5;font-size:10px;font-weight:600;padding:6px}
QToolButton#favoriteItem:hover{background:%7;border-color:%10}
QToolButton#favoriteMoreButton{background:transparent;color:%4;border:0;padding:2px 6px;font-size:16px}
QToolButton#favoriteMoreButton:hover{background:%7;color:%5}
#navItem{color:%4;border-radius:9px;padding:8px 11px;text-align:left;background:transparent;font-weight:550}
#navItem:hover{background:%7;color:%5}
#sidebarTabs{background:transparent;border:0;outline:0;padding:1px 0}
#sidebarTabs::item{color:%4;border:1px solid transparent;border-radius:9px;padding:8px 10px;margin:1px 0;min-height:22px}
#sidebarTabs::item:hover{background:%7;color:%5}
#sidebarTabs::item:selected{background:%8;border-color:%9;color:%5;font-weight:650}
QPushButton,QToolButton{border:0;border-radius:9px;padding:8px 10px}
QPushButton:hover,QToolButton:hover{background:%7}
QToolButton#chromeButton{background:transparent;color:%4;font-size:17px;padding:0}
QToolButton#chromeButton:hover{background:%7;color:%5}
QToolButton#securityIndicator{background:transparent;padding:0}
QToolButton#securityIndicator:hover{background:%7}
#addressBar{background:%3;border:1px solid %9;border-radius:14px;padding:9px 15px;min-height:20px;color:%5;selection-background-color:%8}
#addressBar:focus{border:1px solid %10;background:%11}
QComboBox{background:%3;border:1px solid %9;border-radius:10px;padding:9px 12px;color:%5}
QComboBox:hover{border-color:%10}
QComboBox QAbstractItemView{background:%3;border:1px solid %9;selection-background-color:%8;color:%5;padding:5px}
QTabWidget::pane{border:0;background:%1}
QMenu{background:%3;border:1px solid %9;border-radius:10px;padding:6px;color:%5}
QMenu::item{padding:8px 28px 8px 12px;border-radius:6px}
QMenu::item:selected{background:%7}
QLineEdit,QTextEdit,QListWidget,QListView{selection-background-color:%8}
QScrollBar:vertical{background:transparent;width:8px;margin:3px}
QScrollBar::handle:vertical{background:%9;border-radius:4px;min-height:28px}
QScrollBar::handle:vertical:hover{background:%4}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0}
QStatusBar{background:%2;color:%4;border-top:1px solid %9}
QMessageBox,QDialog{background:%1}
#splitDivider{background:%9;border:0}
)").arg(window).arg(sidebar).arg(surface).arg(muted).arg(text).arg(accent).arg(hover).arg(selected).arg(border).arg(accent).arg(raised);
    if (!grainUrl.isEmpty())
        sheet.replace("#sidebar{background:%2;", "#sidebar{background:%2;background-image:url('" + grainUrl + "');background-repeat:repeat;");
    qApp->setStyleSheet(sheet);
}

void MainWindow::syncSidebarFavorites()
{
    if (!m_sidebarFavorites) return;
    auto *grid = qobject_cast<QGridLayout *>(m_sidebarFavorites->layout());
    if (!grid) return;

    while (QLayoutItem *item = grid->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const QVariantList links = QSettings().value("home/shortcuts").toList();
    int placed = 0;
    for (const QVariant &value : links) {
        if (placed >= 4) break;
        const QVariantMap link = value.toMap();
        const QUrl url = QUrl::fromUserInput(link.value("url").toString());
        if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http") || url.host().isEmpty())
            continue;
        QString title = link.value("title").toString().trimmed();
        if (title.isEmpty()) title = url.host();

        auto *button = new QToolButton(m_sidebarFavorites);
        button->setObjectName("favoriteItem");
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIcon(makeFavoriteIcon(url.host()));
        button->setIconSize(QSize(24, 24));
        button->setText(title.left(13));
        button->setToolTip(title + "\n" + url.toDisplayString());
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(68);
        button->setMaximumHeight(72);
        connect(button, &QToolButton::clicked, this, [this, url] { addTab(url); });
        grid->addWidget(button, placed / 2, placed % 2);
        ++placed;
    }

    if (placed == 0) {
        auto *addFavorite = new QToolButton(m_sidebarFavorites);
        addFavorite->setObjectName("favoriteItem");
        addFavorite->setToolButtonStyle(Qt::ToolButtonTextOnly);
        addFavorite->setText("+  Add a favorite");
        addFavorite->setMinimumHeight(38);
        addFavorite->setCursor(Qt::PointingHandCursor);
        connect(addFavorite, &QToolButton::clicked, this, &MainWindow::customizeHomePage);
        grid->addWidget(addFavorite, 0, 0, 1, 2);
    }
}

void MainWindow::syncSidebarTabs()
{
    if (!m_sidebarTabList || !m_tabs) return;
    const QSignalBlocker blocker(m_sidebarTabList);
    m_sidebarTabList->clear();
    int selectedRow = -1;

    auto appendSection = [this, &selectedRow](const QString &heading, bool pinnedGroup) {
        QVector<int> indices;
        for (int i = 0; i < m_tabs->count(); ++i) {
            QWidget *page = m_tabs->widget(i);
            if (page && m_tabs->isTabVisible(i) && page->property("pinned").toBool() == pinnedGroup)
                indices.append(i);
        }
        if (indices.isEmpty()) return;

        auto *section = new QListWidgetItem(heading);
        section->setFlags(Qt::NoItemFlags);
        QFont sectionFont = section->font();
        sectionFont.setPointSize(8);
        sectionFont.setBold(true);
        section->setFont(sectionFont);
        section->setForeground(QColor(m_darkTheme ? "#8f8998" : "#85808d"));
        section->setSizeHint(QSize(0, 25));
        m_sidebarTabList->addItem(section);

        for (const int i : indices) {
            QWidget *page = m_tabs->widget(i);
            if (!page) continue;
            const auto views = page->findChildren<QWebEngineView *>();
            const bool privateMode = page->property("privateMode").toBool();
            QString title = page->property("tabTitle").toString();
            if (title.isEmpty() && !views.isEmpty()) title = views.first()->title();
            if (title.isEmpty()) title = privateMode ? "Private tab" : "New tab";
            const QString fullTitle = title;
            if (privateMode) title = "Private · " + title;
            auto *item = new QListWidgetItem(title.left(34));
            item->setData(Qt::UserRole, i);
            if (!views.isEmpty() && !views.first()->icon().isNull()) item->setIcon(views.first()->icon());
            else item->setIcon(makeSidebarIcon("page"));
            item->setToolTip(views.isEmpty() ? fullTitle : fullTitle + "\n" + views.first()->url().toDisplayString());
            item->setSizeHint(QSize(0, 36));
            m_sidebarTabList->addItem(item);
            if (i == m_tabs->currentIndex()) selectedRow = m_sidebarTabList->count() - 1;
        }
    };

    appendSection("PINNED", true);
    appendSection("TODAY", false);
    if (selectedRow >= 0) m_sidebarTabList->setCurrentRow(selectedRow);
}

void MainWindow::recordHistory(const QUrl &url, const QString &title, bool privateMode)
{
    if (privateMode || !url.isValid() || url.scheme() == "arcane" ||
        (url.scheme() != "http" && url.scheme() != "https")) return;
    QSettings settings;
    QVariantList history = settings.value("browser/history").toList();
    QVariantMap entry;
    entry["url"] = url.toString();
    entry["title"] = title.isEmpty() ? url.host() : title;
    entry["visited"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    if (!history.isEmpty() && history.last().toMap().value("url").toString() == entry["url"].toString())
        history.removeLast();
    history.append(entry);
    while (history.size() > 2000) history.removeFirst();
    settings.setValue("browser/history", history);
}

void MainWindow::buildNotesWorkspace(QWidget *parent)
{
    auto *root = new QVBoxLayout(parent);
    root->setContentsMargins(28,22,28,22);
    root->setSpacing(14);
    auto *top = new QHBoxLayout;
    auto *headingBox = new QVBoxLayout;
    auto *heading = new QLabel("Your notes",parent);
    heading->setStyleSheet("font-size:26px;font-weight:750;background:transparent;");
    auto *sub = new QLabel("A calm space for ideas, plans and research.",parent);
    sub->setStyleSheet("color:#9993a3;background:transparent;");
    headingBox->addWidget(heading); headingBox->addWidget(sub);
    top->addLayout(headingBox); top->addStretch();
    auto *create = new QPushButton("+  New page",parent); create->setObjectName("sideAction"); top->addWidget(create);
    root->addLayout(top);
    auto *split = new QSplitter(Qt::Horizontal,parent); split->setChildrenCollapsible(false);
    auto *left = new QWidget(split); left->setMinimumWidth(220); left->setMaximumWidth(310);
    auto *ll = new QVBoxLayout(left); ll->setContentsMargins(0,8,12,0);
    m_notesSearch = new QLineEdit(left); m_notesSearch->setPlaceholderText("Search all notes…"); m_notesSearch->setObjectName("addressBar");
    auto *folderRow = new QHBoxLayout;
    m_notesFolderFilter = new QComboBox(left);
    m_notesFolderFilter->setObjectName("notesFolderFilter");
    m_notesFolderFilter->addItem("All folders");
    auto *newFolder = new QPushButton("+ Folder",left);
    folderRow->addWidget(m_notesFolderFilter,1);
    folderRow->addWidget(newFolder);
    auto *label = new QLabel("PAGES",left); label->setObjectName("sectionLabel");
    auto *viewRow = new QHBoxLayout;
    auto *pagesButton = new QPushButton("Pages",left); pagesButton->setObjectName("notesPagesButton");
    auto *trashButton = new QPushButton("Trash",left); trashButton->setObjectName("notesTrashButton");
    viewRow->addWidget(pagesButton); viewRow->addWidget(trashButton);
    m_notesList = new QListWidget(left); m_notesList->setObjectName("sidebarTabs"); m_notesList->setFrameShape(QFrame::NoFrame);
    auto *restore = new QPushButton("Restore page",left); restore->setObjectName("notesRestoreButton"); restore->hide();
    auto *remove = new QPushButton("Move to trash",left); remove->setObjectName("notesDeleteButton");
    ll->addWidget(m_notesSearch); ll->addLayout(folderRow); ll->addWidget(label); ll->addLayout(viewRow); ll->addWidget(m_notesList,1); ll->addWidget(restore); ll->addWidget(remove);
    connect(pagesButton,&QPushButton::clicked,this,[this]{m_showNotesTrash=false;refreshNotesList();});
    connect(trashButton,&QPushButton::clicked,this,[this]{m_showNotesTrash=true;refreshNotesList();});
    auto *right = new QWidget(split); auto *rl = new QVBoxLayout(right); rl->setContentsMargins(20,8,4,0);
    m_notesTitle = new QLineEdit(right); m_notesTitle->setPlaceholderText("Untitled"); m_notesTitle->setStyleSheet("font-size:30px;font-weight:750;border:0;background:transparent;padding:8px 0;");
    auto *folderMeta = new QHBoxLayout;
    folderMeta->addWidget(new QLabel("Folder",right));
    m_noteFolderSelector = new QComboBox(right);
    m_noteFolderSelector->setObjectName("noteFolderSelector");
    folderMeta->addWidget(m_noteFolderSelector);
    folderMeta->addStretch();
    auto *meta = new QLabel("Saved automatically · Stored locally on this device",right); meta->setStyleSheet("color:#9993a3;font-size:11px;background:transparent;");
    auto *tools = new QToolBar(right); tools->setMovable(false); tools->setStyleSheet("QToolBar{border:0;spacing:5px;background:transparent;} QToolButton{padding:7px 10px;border-radius:7px;}");
    m_notesEditor = new SlashNotesEditor(right); m_notesEditor->setAcceptRichText(true); m_notesEditor->setPlaceholderText("Start writing…  ·  Type / for blocks");
    m_notesEditor->setStyleSheet("QTextEdit{border:0;background:transparent;font-size:15px;padding:8px 0;}");
    auto action=[&](const QString &name,auto fn){QAction *a=tools->addAction(name);connect(a,&QAction::triggered,right,fn);};
    action("Text",[this]{m_notesEditor->setFocus();});
    action("H1",[this]{QTextCursor c=m_notesEditor->textCursor();QTextBlockFormat b;b.setHeadingLevel(1);c.mergeBlockFormat(b);});
    action("H2",[this]{QTextCursor c=m_notesEditor->textCursor();QTextBlockFormat b;b.setHeadingLevel(2);c.mergeBlockFormat(b);});
    action("H3",[this]{QTextCursor c=m_notesEditor->textCursor();QTextBlockFormat b;b.setHeadingLevel(3);c.mergeBlockFormat(b);});
    action("• List",[this]{m_notesEditor->textCursor().insertList(QTextListFormat::ListDisc);});
    action("1. List",[this]{m_notesEditor->textCursor().insertList(QTextListFormat::ListDecimal);});
    action("☐ To-do",[this]{m_notesEditor->textCursor().insertText("☐  ");});
    action("Quote",[this]{QTextCursor c=m_notesEditor->textCursor();QTextBlockFormat b;b.setLeftMargin(22);b.setBackground(QColor("#302a3a"));c.mergeBlockFormat(b);QTextCharFormat f;f.setFontItalic(true);c.mergeCharFormat(f);});
    action("Code",[this]{QTextCursor c=m_notesEditor->textCursor();QTextBlockFormat b;b.setBackground(QColor("#24212b"));b.setLeftMargin(12);c.mergeBlockFormat(b);QTextCharFormat f;f.setFontFamily("Consolas");f.setForeground(QColor("#d8c7ed"));c.mergeCharFormat(f);});
    action("Callout",[this]{QTextCursor c=m_notesEditor->textCursor();QTextBlockFormat b;b.setBackground(QColor("#302a3a"));b.setLeftMargin(16);b.setTopMargin(5);b.setBottomMargin(5);c.mergeBlockFormat(b);});
    action("Table",[this]{m_notesEditor->textCursor().insertTable(2,2);});
    action("Divider",[this]{m_notesEditor->textCursor().insertHtml("<hr/>");});
    static_cast<SlashNotesEditor *>(m_notesEditor)->setCommandHandler([this](const QString &command) {
        QTextCursor cursor=m_notesEditor->textCursor();
        if(command=="h1"||command=="h2"||command=="h3"){QTextBlockFormat b;b.setHeadingLevel(command=="h1"?1:command=="h2"?2:3);cursor.mergeBlockFormat(b);}
        else if(command=="bullets")cursor.insertList(QTextListFormat::ListDisc);
        else if(command=="numbers")cursor.insertList(QTextListFormat::ListDecimal);
        else if(command=="todo")cursor.insertText("☐  ");
        else if(command=="quote"){QTextBlockFormat b;b.setLeftMargin(22);b.setBackground(QColor("#302a3a"));cursor.mergeBlockFormat(b);QTextCharFormat f;f.setFontItalic(true);cursor.mergeCharFormat(f);}
        else if(command=="code"){QTextBlockFormat b;b.setBackground(QColor("#24212b"));b.setLeftMargin(12);cursor.mergeBlockFormat(b);QTextCharFormat f;f.setFontFamily("Consolas");f.setForeground(QColor("#d8c7ed"));cursor.mergeCharFormat(f);}
        else if(command=="callout"){QTextBlockFormat b;b.setBackground(QColor("#302a3a"));b.setLeftMargin(16);b.setTopMargin(5);b.setBottomMargin(5);cursor.mergeBlockFormat(b);}
        else if(command=="table")cursor.insertTable(2,2);
        else if(command=="divider")cursor.insertHtml("<hr/>");
        m_notesEditor->setFocus();
    });
    rl->addWidget(m_notesTitle);rl->addLayout(folderMeta);rl->addWidget(meta);rl->addWidget(tools);rl->addWidget(m_notesEditor,1);
    split->addWidget(left);split->addWidget(right);split->setStretchFactor(1,1);split->setSizes({245,760});root->addWidget(split,1);
    auto *timer=new QTimer(parent);timer->setSingleShot(true);timer->setInterval(700);
    auto save=[this]{
        if(m_selectedNoteId.isEmpty())return;
        QSettings st;QVariantList ns=st.value("browser/notes").toList();
        for(int i=0;i<ns.size();++i){QVariantMap n=ns[i].toMap();if(n.value("id").toString()!=m_selectedNoteId)continue;
            n["title"]=m_notesTitle->text().trimmed().isEmpty()?"Untitled":m_notesTitle->text().trimmed();
            n["html"]=m_notesEditor->toHtml();n["body"]=m_notesEditor->toPlainText();
            n["updated"]=QDateTime::currentDateTimeUtc();ns[i]=n;break;}
        st.setValue("browser/notes",ns);refreshNotesList();
    };
    connect(timer,&QTimer::timeout,parent,save);
    connect(m_notesTitle,&QLineEdit::textChanged,parent,[timer]{timer->start();});
    connect(m_notesEditor,&QTextEdit::textChanged,parent,[timer]{timer->start();});
    connect(m_notesSearch,&QLineEdit::textChanged,this,[this]{refreshNotesList();});
    connect(m_notesFolderFilter,&QComboBox::currentTextChanged,this,[this]{refreshNotesList();});
    connect(newFolder,&QPushButton::clicked,this,[this]{
        bool ok=false;
        const QString name=QInputDialog::getText(this,"New notes folder","Folder name:",
            QLineEdit::Normal,QString(),&ok).trimmed();
        if(!ok||name.isEmpty())return;
        QSettings st;
        const QString key="browser/noteFolders/"+QString::fromLatin1(QUrl::toPercentEncoding(m_currentWorkspace));
        QStringList folders=st.value(key).toStringList();
        for(const QString &folder:folders)if(folder.compare(name,Qt::CaseInsensitive)==0){
            QMessageBox::information(this,"Folder exists","A folder with that name already exists.");
            return;
        }
        folders.append(name);
        st.setValue(key,folders);
        refreshNotesList();
        m_notesFolderFilter->setCurrentText(name);
    });
    connect(m_noteFolderSelector,&QComboBox::currentTextChanged,this,[this](const QString &folder){
        if(m_selectedNoteId.isEmpty()||folder.isEmpty())return;
        QSettings st;QVariantList ns=st.value("browser/notes").toList();
        for(int i=0;i<ns.size();++i){QVariantMap n=ns[i].toMap();if(n.value("id").toString()==m_selectedNoteId){n["folder"]=folder;ns[i]=n;break;}}
        st.setValue("browser/notes",ns);
        refreshNotesList();
    });
    connect(m_notesList,&QListWidget::currentRowChanged,this,[this,timer,restore,remove](int row){
        if(row<0){restore->hide();return;}timer->stop();
        if(!m_selectedNoteId.isEmpty()){
            QSettings st;QVariantList ns=st.value("browser/notes").toList();
            for(int i=0;i<ns.size();++i){QVariantMap n=ns[i].toMap();if(n.value("id").toString()==m_selectedNoteId){n["title"]=m_notesTitle->text();n["html"]=m_notesEditor->toHtml();n["body"]=m_notesEditor->toPlainText();ns[i]=n;break;}}st.setValue("browser/notes",ns);
        }
        const QString id=m_notesList->item(row)->data(Qt::UserRole).toString();QSettings st;const QVariantList ns=st.value("browser/notes").toList();
        for(const QVariant &v:ns){const QVariantMap n=v.toMap();if(n.value("id").toString()!=id)continue;
            m_selectedNoteId=id;restore->setVisible(n.value("trashed").toBool());
            remove->setText(n.value("trashed").toBool()?"Delete permanently":"Move to trash");
            m_notesTitle->setText(n.value("title","Untitled").toString());
            {
                QSignalBlocker folderSignals(m_noteFolderSelector);
                m_noteFolderSelector->clear();
                QStringList folders=QSettings().value("browser/noteFolders/"+QString::fromLatin1(QUrl::toPercentEncoding(m_currentWorkspace))).toStringList();
                if(!folders.contains("General"))folders.prepend("General");
                const QString currentFolder=n.value("folder","General").toString();
                if(!folders.contains(currentFolder))folders.append(currentFolder);
                m_noteFolderSelector->addItems(folders);
                m_noteFolderSelector->setCurrentText(currentFolder);
            }
            if(n.contains("html"))m_notesEditor->setHtml(n.value("html").toString());else m_notesEditor->setPlainText(n.value("body").toString());break;}
    });
    connect(create,&QPushButton::clicked,this,[this]{
        m_showNotesTrash=false;
        QSettings st;QVariantList ns=st.value("browser/notes").toList();const QString id=QUuid::createUuid().toString(QUuid::WithoutBraces);
        ns.append(QVariantMap{{"id",id},{"title","Untitled"},{"body",""},{"html",""},{"workspace",m_currentWorkspace},{"folder",m_notesFolderFilter->currentText()=="All folders"||m_notesFolderFilter->currentText().isEmpty()?"General":m_notesFolderFilter->currentText()}});
        st.setValue("browser/notes",ns);refreshNotesList();
        for(int i=0;i<m_notesList->count();++i)if(m_notesList->item(i)->data(Qt::UserRole).toString()==id){m_notesList->setCurrentRow(i);break;}
        m_notesTitle->setFocus();m_notesTitle->selectAll();
    });
    connect(restore,&QPushButton::clicked,this,[this,timer]{
        timer->stop();QSettings st;QVariantList ns=st.value("browser/notes").toList();
        for(int i=0;i<ns.size();++i){QVariantMap n=ns[i].toMap();if(n.value("id").toString()==m_selectedNoteId){n["trashed"]=false;n.remove("trashedAt");ns[i]=n;break;}}
        st.setValue("browser/notes",ns);m_showNotesTrash=false;refreshNotesList();
    });
    connect(remove,&QPushButton::clicked,this,[this,timer]{
        timer->stop();QSettings st;QVariantList ns=st.value("browser/notes").toList();
        for(int i=ns.size()-1;i>=0;--i){QVariantMap n=ns[i].toMap();if(n.value("id").toString()!=m_selectedNoteId)continue;
            if(m_showNotesTrash){if(QMessageBox::question(this,"Delete page permanently?","This page cannot be recovered after permanent deletion.")!=QMessageBox::Yes)return;ns.removeAt(i);}
            else{n["trashed"]=true;n["trashedAt"]=QDateTime::currentDateTimeUtc();ns[i]=n;}
            break;
        }
        st.setValue("browser/notes",ns);m_selectedNoteId.clear();m_notesTitle->clear();m_notesEditor->clear();refreshNotesList();
    });
    refreshNotesList();
}
void MainWindow::refreshNotesList()
{
    if(!m_notesList)return;
    QSettings st;
    QVariantList ns=st.value("browser/notes").toList();
    bool migrated=false;
    for(int i=0;i<ns.size();++i){
        QVariantMap n=ns[i].toMap();
        if(n.value("id").toString().isEmpty()){n["id"]=QUuid::createUuid().toString(QUuid::WithoutBraces);migrated=true;}
        if(!n.contains("workspace")){n["workspace"]=m_currentWorkspace;migrated=true;}
        if(!n.contains("folder")||n.value("folder").toString().trimmed().isEmpty()){n["folder"]="General";migrated=true;}
        ns[i]=n;
    }
    if(migrated)st.setValue("browser/notes",ns);

    const QString folderKey="browser/noteFolders/"+QString::fromLatin1(QUrl::toPercentEncoding(m_currentWorkspace));
    QStringList folderNames=st.value(folderKey).toStringList();
    if(!folderNames.contains("General"))folderNames.prepend("General");
    for(const QVariant &value:ns){
        const QVariantMap note=value.toMap();
        if(note.value("workspace",m_currentWorkspace).toString()!=m_currentWorkspace||note.value("trashed").toBool())continue;
        const QString folder=note.value("folder","General").toString();
        if(!folderNames.contains(folder))folderNames.append(folder);
    }
    const QString previousFolder=m_notesFolderFilter?m_notesFolderFilter->currentText():QString("All folders");
    if(m_notesFolderFilter){
        QSignalBlocker folderSignals(m_notesFolderFilter);
        m_notesFolderFilter->clear();
        m_notesFolderFilter->addItem("All folders");
        m_notesFolderFilter->addItems(folderNames);
        m_notesFolderFilter->setCurrentText(folderNames.contains(previousFolder)?previousFolder:"All folders");
    }
    const QString folderFilter=m_notesFolderFilter?m_notesFolderFilter->currentText():QString("All folders");
    const QString query=m_notesSearch?m_notesSearch->text():QString();
    const QString selected=m_selectedNoteId;
    QSignalBlocker listSignals(m_notesList);
    m_notesList->clear();
    if(auto *pages=m_notesPage->findChild<QPushButton*>("notesPagesButton"))pages->setEnabled(!m_showNotesTrash);
    if(auto *trash=m_notesPage->findChild<QPushButton*>("notesTrashButton"))trash->setEnabled(m_showNotesTrash);
    if(auto *remove=m_notesPage->findChild<QPushButton*>("notesDeleteButton"))remove->setText(m_showNotesTrash?"Delete permanently":"Move to trash");
    bool selectedVisible=false;
    for(const QVariant &v:ns){
        const QVariantMap n=v.toMap();
        if(n.value("workspace",m_currentWorkspace).toString()!=m_currentWorkspace)continue;
        if(n.value("trashed").toBool()!=m_showNotesTrash)continue;
        if(!m_showNotesTrash&&folderFilter!="All folders"&&n.value("folder","General").toString()!=folderFilter)continue;
        const QString title=n.value("title","Untitled").toString(),body=n.value("body").toString();
        if(!query.isEmpty()&&!title.contains(query,Qt::CaseInsensitive)&&!body.contains(query,Qt::CaseInsensitive))continue;
        auto *item=new QListWidgetItem(title);
        item->setData(Qt::UserRole,n.value("id").toString());
        m_notesList->addItem(item);
        if(n.value("id").toString()==selected){m_notesList->setCurrentItem(item);selectedVisible=true;}
    }
    if(!selectedVisible){
        m_selectedNoteId.clear();
        m_notesTitle->clear();
        m_notesEditor->clear();
        if(auto *restore=m_notesPage->findChild<QPushButton*>("notesRestoreButton"))restore->hide();
    }
    listSignals.unblock();
    if(m_notesList->count()&&m_notesList->currentRow()<0)m_notesList->setCurrentRow(0);
}
void MainWindow::showNotesManager()
{
    QWidget *tab=m_tabs?m_tabs->currentWidget():nullptr;
    if(tab&&tab->property("privateMode").toBool()){statusBar()->showMessage("Notes are unavailable in private browsing.",3500);return;}
    if(m_contentStack&&m_notesPage)m_contentStack->setCurrentWidget(m_notesPage);
    refreshNotesList();
}
void MainWindow::showBookmarksManager()
{
    QSettings settings;
    QVariantList bookmarks = settings.value("browser/bookmarks").toList();
    QDialog dialog(this);
    dialog.setWindowTitle("ARCANE Bookmarks");
    dialog.resize(760, 500);
    auto *layout = new QVBoxLayout(&dialog);
    auto *search = new QLineEdit(&dialog);
    search->setPlaceholderText("Search bookmarks");
    auto *folder = new QComboBox(&dialog);
    folder->setEditable(true);
    folder->addItem("All folders");
    folder->addItem("General");
    for (const QVariant &entry : bookmarks) {
        const QString name = entry.toMap().value("folder", "General").toString();
        if (folder->findText(name) < 0) folder->addItem(name);
    }
    auto *list = new QListWidget(&dialog);
    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Bookmark current page", &dialog);
    auto *open = new QPushButton("Open", &dialog);
    auto *remove = new QPushButton("Remove", &dialog);
    buttons->addWidget(add); buttons->addWidget(open); buttons->addWidget(remove);
    layout->addWidget(search);
    layout->addWidget(folder);
    layout->addWidget(list, 1);
    layout->addLayout(buttons);

    auto refresh = [&] {
        list->clear();
        for (int i = 0; i < bookmarks.size(); ++i) {
            const QVariantMap b = bookmarks[i].toMap();
            if (folder->currentText() != "All folders" &&
                b.value("folder", "General").toString() != folder->currentText()) continue;
            if (!b.value("title").toString().contains(search->text(), Qt::CaseInsensitive) &&
                !b.value("url").toString().contains(search->text(), Qt::CaseInsensitive)) continue;
            auto *item = new QListWidgetItem(b.value("title").toString() + "  —  " +
                b.value("url").toString());
            item->setData(Qt::UserRole, i);
            item->setToolTip(b.value("folder", "General").toString());
            list->addItem(item);
        }
    };
    refresh();
    connect(search, &QLineEdit::textChanged, &dialog, [&](const QString &) { refresh(); });
    connect(folder, &QComboBox::currentTextChanged, &dialog, [&](const QString &) { refresh(); });
    connect(add, &QPushButton::clicked, &dialog, [&] {
        QWebEngineView *view = currentView();
        const QWidget *activeTab = m_tabs ? m_tabs->currentWidget() : nullptr;
        if ((activeTab && activeTab->property("privateMode").toBool()) ||
            !view || !view->url().isValid() || view->url().scheme() == "arcane") {
            statusBar()->showMessage("Private tabs are not saved to bookmarks", 2500);
            return;
        }
        const QString title = view->title().isEmpty() ? view->url().host() : view->title();
        for (const QVariant &item : bookmarks)
            if (item.toMap().value("url").toString() == view->url().toString()) return;
        const QString selectedFolder = folder->currentText() == "All folders" ? "General" : folder->currentText();
        bookmarks.append(QVariantMap{{"title", title}, {"url", view->url().toString()},
            {"folder", selectedFolder.isEmpty() ? "General" : selectedFolder}});
        if (folder->findText(selectedFolder) < 0) folder->addItem(selectedFolder);
        settings.setValue("browser/bookmarks", bookmarks);
        refresh(); list->setCurrentRow(list->count() - 1);
    });
    auto openSelected = [&] {
        if (!list->currentItem()) return;
        const int row = list->currentItem()->data(Qt::UserRole).toInt();
        if (row < 0 || row >= bookmarks.size()) return;
        const QWidget *activeTab = m_tabs ? m_tabs->currentWidget() : nullptr;
        const bool privateMode = activeTab && activeTab->property("privateMode").toBool();
        addTab(QUrl(bookmarks[row].toMap().value("url").toString()), privateMode);
    };
    connect(open, &QPushButton::clicked, &dialog, openSelected);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, [openSelected](QListWidgetItem *) { openSelected(); });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        if (!list->currentItem()) return;
        const int row = list->currentItem()->data(Qt::UserRole).toInt();
        if (row < 0 || row >= bookmarks.size()) return;
        bookmarks.removeAt(row);
        settings.setValue("browser/bookmarks", bookmarks);
        refresh();
    });
    dialog.exec();
    settings.setValue("browser/bookmarks", bookmarks);
}

void MainWindow::showHistoryManager()
{
    QSettings settings;
    QVariantList history = settings.value("browser/history").toList();
    QDialog dialog(this);
    dialog.setWindowTitle("ARCANE History");
    dialog.resize(760, 500);
    auto *layout = new QVBoxLayout(&dialog);
    auto *search = new QLineEdit(&dialog);
    search->setPlaceholderText("Search history");
    auto *list = new QListWidget(&dialog);
    auto *buttons = new QHBoxLayout;
    auto *open = new QPushButton("Open selected", &dialog);
    auto *remove = new QPushButton("Remove selected", &dialog);
    auto *clear = new QPushButton("Clear all history", &dialog);
    buttons->addWidget(open); buttons->addWidget(remove); buttons->addWidget(clear);
    layout->addWidget(search);
    layout->addWidget(list, 1);
    layout->addLayout(buttons);
    auto refresh = [&] {
        list->clear();
        for (int i = history.size() - 1; i >= 0; --i) {
            const QVariantMap item = history[i].toMap();
            const QString title = item.value("title").toString();
            const QString url = item.value("url").toString();
            if (!title.contains(search->text(), Qt::CaseInsensitive) &&
                !url.contains(search->text(), Qt::CaseInsensitive)) continue;
            auto *row = new QListWidgetItem(title + "  —  " + url);
            row->setData(Qt::UserRole, i);
            row->setToolTip(item.value("visited").toString());
            list->addItem(row);
        }
    };
    refresh();
    connect(search, &QLineEdit::textChanged, &dialog, [&](const QString &) { refresh(); });
    auto openSelected = [&] {
        if (!list->currentItem()) return;
        const int index = list->currentItem()->data(Qt::UserRole).toInt();
        if (index >= 0 && index < history.size()) {
            const QWidget *activeTab = m_tabs ? m_tabs->currentWidget() : nullptr;
            const bool privateMode = activeTab && activeTab->property("privateMode").toBool();
            addTab(QUrl(history[index].toMap().value("url").toString()), privateMode);
        }
    };
    connect(open, &QPushButton::clicked, &dialog, openSelected);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, [openSelected](QListWidgetItem *) { openSelected(); });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        if (!list->currentItem()) return;
        const int index = list->currentItem()->data(Qt::UserRole).toInt();
        if (index < 0 || index >= history.size()) return;
        history.removeAt(index);
        settings.setValue("browser/history", history);
        refresh();
    });
    connect(clear, &QPushButton::clicked, &dialog, [&] {
        if (QMessageBox::question(&dialog, "Clear history",
            "Delete all saved browsing history?") != QMessageBox::Yes) return;
        history.clear();
        settings.remove("browser/history");
        refresh();
    });
    dialog.exec();
    settings.setValue("browser/history", history);
}

void MainWindow::handleDownload(QWebEngineDownloadRequest *download, bool privateMode)
{
    if (!download) return;
    const QString suggested = download->suggestedFileName();
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString target = QFileDialog::getSaveFileName(this, "Save download",
        QDir(folder).filePath(suggested.isEmpty() ? "download" : suggested));
    if (target.isEmpty()) {
        download->cancel();
        return;
    }
    const QFileInfo fileInfo(target);
    download->setDownloadDirectory(fileInfo.absolutePath());
    download->setDownloadFileName(fileInfo.fileName());
    m_activeDownloads.append(QPointer<QWebEngineDownloadRequest>(download));
    connect(download, &QWebEngineDownloadRequest::stateChanged, this,
        [this, download, target, privateMode](QWebEngineDownloadRequest::DownloadState state) {
            if (state == QWebEngineDownloadRequest::DownloadCompleted) {
                if (!privateMode) {
                    QSettings settings;
                    QVariantList items = settings.value("browser/downloads").toList();
                    items.prepend(QVariantMap{{"path", target}, {"date", QDateTime::currentDateTime().toString(Qt::ISODate)}});
                    while (items.size() > 300) items.removeLast();
                    settings.setValue("browser/downloads", items);
                }
                statusBar()->showMessage("Download completed: " + QFileInfo(target).fileName(), 5000);
            } else if (state == QWebEngineDownloadRequest::DownloadInterrupted) {
                statusBar()->showMessage("Download interrupted", 5000);
            }
            if (state == QWebEngineDownloadRequest::DownloadCompleted ||
                state == QWebEngineDownloadRequest::DownloadInterrupted) {
                for (int i = m_activeDownloads.size() - 1; i >= 0; --i)
                    if (m_activeDownloads[i].isNull() || m_activeDownloads[i] == download)
                        m_activeDownloads.removeAt(i);
            }
        });
    download->accept();
}

void MainWindow::showDownloadsManager()
{
    QSettings settings;
    QVariantList items = settings.value("browser/downloads").toList();
    QDialog dialog(this);
    dialog.setWindowTitle("ARCANE Downloads");
    dialog.resize(760, 480);
    auto *layout = new QVBoxLayout(&dialog);
    auto *list = new QListWidget(&dialog);
    auto *buttons = new QHBoxLayout;
    auto *open = new QPushButton("Open file", &dialog);
    auto *cancel = new QPushButton("Cancel active download", &dialog);
    auto *remove = new QPushButton("Remove from list", &dialog);
    buttons->addWidget(open); buttons->addWidget(cancel); buttons->addWidget(remove);
    layout->addWidget(list, 1); layout->addLayout(buttons);
    auto refresh = [&] {
        list->clear();
        for (int i = 0; i < m_activeDownloads.size(); ++i) {
            const auto download = m_activeDownloads[i];
            if (!download) continue;
            auto *row = new QListWidgetItem("Downloading  ·  " + download->suggestedFileName());
            row->setData(Qt::UserRole, "active");
            row->setData(Qt::UserRole + 1, i);
            list->addItem(row);
        }
        for (int i = 0; i < items.size(); ++i) {
            const QString path = items[i].toMap().value("path").toString();
            auto *row = new QListWidgetItem(QFileInfo(path).fileName() + "  —  " + path);
            row->setData(Qt::UserRole, "completed");
            row->setData(Qt::UserRole + 1, i);
            list->addItem(row);
        }
    };
    refresh();
    auto openSelected = [&] {
        if (!list->currentItem() || list->currentItem()->data(Qt::UserRole).toString() != "completed") return;
        const int row = list->currentItem()->data(Qt::UserRole + 1).toInt();
        if (row >= 0 && row < items.size())
            QDesktopServices::openUrl(QUrl::fromLocalFile(items[row].toMap().value("path").toString()));
    };
    connect(open, &QPushButton::clicked, &dialog, openSelected);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, [openSelected](QListWidgetItem *) { openSelected(); });
    connect(cancel, &QPushButton::clicked, &dialog, [&] {
        if (!list->currentItem() || list->currentItem()->data(Qt::UserRole).toString() != "active") return;
        const int row = list->currentItem()->data(Qt::UserRole + 1).toInt();
        if (row < 0 || row >= m_activeDownloads.size() || !m_activeDownloads[row]) return;
        m_activeDownloads[row]->cancel();
        refresh();
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        if (!list->currentItem() || list->currentItem()->data(Qt::UserRole).toString() != "completed") return;
        const int row = list->currentItem()->data(Qt::UserRole + 1).toInt();
        if (row < 0 || row >= items.size()) return;
        items.removeAt(row);
        settings.setValue("browser/downloads", items);
        refresh();
    });
    auto *refreshTimer = new QTimer(&dialog);
    refreshTimer->setInterval(1000);
    connect(refreshTimer, &QTimer::timeout, &dialog, refresh);
    refreshTimer->start();
    dialog.exec();
}

void MainWindow::importBookmarksHtml()
{
    const QString path = QFileDialog::getOpenFileName(this, "Import bookmarks",
        QString(), "Bookmark HTML (*.html *.htm)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Import failed", "ARCANE could not read that file.");
        return;
    }
    const QString html = QString::fromUtf8(file.readAll());
    const QRegularExpression linkPattern(
        R"(<A\s+[^>]*HREF=["']([^"']+)["'][^>]*>(.*?)</A>)",
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    QSettings settings;
    QVariantList bookmarks = settings.value("browser/bookmarks").toList();
    int imported = 0;
    auto matches = linkPattern.globalMatch(html);
    while (matches.hasNext()) {
        const auto match = matches.next();
        const QUrl url(match.captured(1).trimmed());
        if (!url.isValid() || (url.scheme() != "http" && url.scheme() != "https")) continue;
        bool exists = false;
        for (const QVariant &v : bookmarks)
            if (v.toMap().value("url").toString() == url.toString()) { exists = true; break; }
        if (exists) continue;
        QString title = match.captured(2);
        title.remove(QRegularExpression("<[^>]*>"));
        title = title.trimmed();
        bookmarks.append(QVariantMap{{"title", title.isEmpty() ? url.host() : title}, {"url", url.toString()}});
        ++imported;
    }
    settings.setValue("browser/bookmarks", bookmarks);
    QMessageBox::information(this, "Import complete",
        QString("Imported %1 bookmarks. Existing bookmarks were kept.").arg(imported));
}


void MainWindow::importBrowserData()
{
    const QString localRoot = qEnvironmentVariable("LOCALAPPDATA",
        QDir::homePath() + "/AppData/Local");
    const QString roamingRoot = qEnvironmentVariable("APPDATA",
        QDir::homePath() + "/AppData/Roaming");
    auto detectedProfile = [localRoot, roamingRoot](const QString &browser) -> QString {
        if (browser == "Firefox") {
            QDir profiles(roamingRoot + "/Mozilla/Firefox/Profiles");
            const QStringList dirs = profiles.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
            for (const QString &dir : dirs)
                if (QFileInfo::exists(profiles.filePath(dir + "/places.sqlite")))
                    return profiles.filePath(dir);
            return {};
        }
        QString root;
        if (browser == "Chrome") root = localRoot + "/Google/Chrome/User Data";
        else if (browser == "Edge") root = localRoot + "/Microsoft/Edge/User Data";
        else if (browser == "Brave") root = localRoot + "/BraveSoftware/Brave-Browser/User Data";
        else if (browser == "Opera") root = roamingRoot + "/Opera Software/Opera Stable";
        if (root.isEmpty()) return {};
        if (QFileInfo::exists(root + "/Bookmarks") || QFileInfo::exists(root + "/History"))
            return root;
        const QStringList profiles = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QString &profile : profiles)
            if (QFileInfo::exists(root + "/" + profile + "/Bookmarks") ||
                QFileInfo::exists(root + "/" + profile + "/History"))
                return root + "/" + profile;
        return {};
    };

    QDialog dialog(this);
    dialog.setWindowTitle("Import browser data");
    dialog.resize(570, 300);
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout;
    auto *browser = new QComboBox(&dialog);
    browser->addItems({"Chrome", "Microsoft Edge", "Brave", "Opera", "Firefox", "HTML bookmarks file"});
    auto *profilePath = new QLineEdit(&dialog);
    auto *browse = new QPushButton("Browse…", &dialog);
    auto *pathRow = new QWidget(&dialog);
    auto *pathLayout = new QHBoxLayout(pathRow);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    pathLayout->addWidget(profilePath, 1);
    pathLayout->addWidget(browse);
    auto *bookmarksCheck = new QCheckBox("Bookmarks", &dialog);
    auto *historyCheck = new QCheckBox("Browsing history", &dialog);
    auto *searchSettingsCheck = new QCheckBox("Search engine preference", &dialog);
    bookmarksCheck->setChecked(true);
    historyCheck->setChecked(true);
    auto *categories = new QWidget(&dialog);
    auto *categoryLayout = new QVBoxLayout(categories);
    categoryLayout->setContentsMargins(0, 0, 0, 0);
    categoryLayout->addWidget(bookmarksCheck);
    categoryLayout->addWidget(historyCheck);
    categoryLayout->addWidget(searchSettingsCheck);
    auto *notice = new QLabel(
        "ARCANE copies selected data into its own profile. Passwords, payment methods, and extensions are not imported.",
        &dialog);
    notice->setWordWrap(true);
    form->addRow("Source browser", browser);
    form->addRow("Profile folder", pathRow);
    form->addRow("Import categories", categories);
    layout->addLayout(form);
    layout->addWidget(notice);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText("Import");
    layout->addWidget(buttons);

    auto updateDetectedPath = [&] {
        const QString selected = browser->currentText();
        if (selected == "HTML bookmarks file") {
            profilePath->setText(QString());
            profilePath->setPlaceholderText("Choose an exported bookmarks HTML file");
            historyCheck->setChecked(false);
            historyCheck->setEnabled(false);
            searchSettingsCheck->setChecked(false);
            searchSettingsCheck->setEnabled(false);
            return;
        }
        historyCheck->setEnabled(true);
        searchSettingsCheck->setEnabled(true);
        profilePath->setPlaceholderText("Detected profile folder");
        profilePath->setText(detectedProfile(selected == "Microsoft Edge" ? "Edge" : selected));
    };
    connect(browser, &QComboBox::currentTextChanged, &dialog, updateDetectedPath);
    connect(browse, &QPushButton::clicked, &dialog, [&] {
        if (browser->currentText() == "HTML bookmarks file") {
            const QString file = QFileDialog::getOpenFileName(&dialog, "Choose bookmarks export",
                QString(), "Bookmarks HTML (*.html *.htm)");
            if (!file.isEmpty()) profilePath->setText(file);
        } else {
            const QString dir = QFileDialog::getExistingDirectory(&dialog, "Choose browser profile folder",
                profilePath->text());
            if (!dir.isEmpty()) profilePath->setText(dir);
        }
    });
    updateDetectedPath();
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    if (!bookmarksCheck->isChecked() && !historyCheck->isChecked() &&
        !searchSettingsCheck->isChecked()) {
        QMessageBox::information(this, "Nothing selected", "Select at least one data category.");
        return;
    }

    const QString source = profilePath->text().trimmed();
    if (source.isEmpty()) {
        QMessageBox::warning(this, "Profile not found", "Choose the browser profile folder or an exported bookmarks file.");
        return;
    }
    const QString sourceBrowser = browser->currentText();
    QSettings settings;
    QVariantList savedBookmarks = settings.value("browser/bookmarks").toList();
    QVariantList savedHistory = settings.value("browser/history").toList();
    int importedBookmarks = 0;
    int importedHistory = 0;
    QStringList errors;

    auto appendBookmark = [&](const QString &title, const QString &rawUrl) {
        const QUrl url(rawUrl.trimmed());
        if (!url.isValid() || (url.scheme() != "http" && url.scheme() != "https")) return;
        for (const QVariant &entry : savedBookmarks)
            if (entry.toMap().value("url").toString() == url.toString()) return;
        savedBookmarks.append(QVariantMap{{"title", title.trimmed().isEmpty() ? url.host() : title.trimmed()},
            {"url", url.toString()}});
        ++importedBookmarks;
    };
    auto appendHistory = [&](const QString &title, const QString &rawUrl, const QString &visited) {
        const QUrl url(rawUrl.trimmed());
        if (!url.isValid() || (url.scheme() != "http" && url.scheme() != "https")) return;
        for (const QVariant &entry : savedHistory)
            if (entry.toMap().value("url").toString() == url.toString() &&
                entry.toMap().value("visited").toString() == visited) return;
        savedHistory.append(QVariantMap{{"title", title.trimmed().isEmpty() ? url.host() : title.trimmed()},
            {"url", url.toString()}, {"visited", visited}});
        ++importedHistory;
    };

    if (bookmarksCheck->isChecked()) {
        if (sourceBrowser == "HTML bookmarks file") {
            QFile file(source);
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                errors.append("Could not read the selected bookmarks file.");
            } else {
                const QString html = QString::fromUtf8(file.readAll());
                const QRegularExpression pattern(
                    R"(<A\s+[^>]*HREF=["']([^"']+)["'][^>]*>(.*?)</A>)",
                    QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
                auto matches = pattern.globalMatch(html);
                while (matches.hasNext()) {
                    const auto m = matches.next();
                    QString title = m.captured(2);
                    title.remove(QRegularExpression("<[^>]*>"));
                    appendBookmark(title, m.captured(1));
                }
            }
        } else if (sourceBrowser == "Firefox") {
            // Firefox keeps bookmarks in places.sqlite. Work from a temporary
            // copy so a running browser does not lock the source database.
        } else {
            QFile file(QDir(source).filePath("Bookmarks"));
            if (!file.open(QIODevice::ReadOnly)) {
                errors.append("Could not open the Chromium Bookmarks JSON file.");
            } else {
                QJsonParseError parseError;
                const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
                if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                    errors.append("The browser bookmarks file is not valid JSON.");
                } else {
                    std::function<void(const QJsonValue &)> visit;
                    visit = [&](const QJsonValue &value) {
                        if (value.isArray()) {
                            for (const QJsonValue &child : value.toArray()) visit(child);
                        } else if (value.isObject()) {
                            const QJsonObject object = value.toObject();
                            if (object.value("type").toString() == "url")
                                appendBookmark(object.value("name").toString(), object.value("url").toString());
                            visit(object.value("children"));
                        }
                    };
                    visit(document.object().value("roots"));
                }
            }
        }
    }

    if (sourceBrowser == "Firefox" && (bookmarksCheck->isChecked() || historyCheck->isChecked())) {
        const QString dbPath = sourceBrowser == "Firefox" ? QDir(source).filePath("places.sqlite") : QString();
        QTemporaryDir temp;
        const QString copyPath = temp.filePath("places-import.sqlite");
        if (!QFileInfo::exists(dbPath) || !QFile::copy(dbPath, copyPath)) {
            errors.append("Could not create a temporary copy of Firefox places.sqlite.");
        } else {
            const QString connection = "arcane-import-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
            {
                QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connection);
                db.setDatabaseName(copyPath);
                if (!db.open()) {
                    errors.append("Could not open Firefox's SQLite profile database: " + db.lastError().text());
                } else {
                    if (bookmarksCheck->isChecked()) {
                        QSqlQuery query(db);
                        if (query.exec("SELECT p.title, p.url FROM moz_bookmarks b JOIN moz_places p ON b.fk=p.id WHERE b.type=1")) {
                            while (query.next()) appendBookmark(query.value(0).toString(), query.value(1).toString());
                        } else errors.append("Firefox bookmark data could not be read.");
                    }
                    if (historyCheck->isChecked()) {
                        QSqlQuery query(db);
                        if (query.exec("SELECT p.title, p.url, MAX(v.visit_date) FROM moz_places p JOIN moz_historyvisits v ON v.place_id=p.id GROUP BY p.id ORDER BY MAX(v.visit_date) DESC LIMIT 2000")) {
                            while (query.next()) {
                                const qint64 micros = query.value(2).toLongLong();
                                const QString visited = QDateTime::fromMSecsSinceEpoch(micros / 1000).toString(Qt::ISODate);
                                appendHistory(query.value(0).toString(), query.value(1).toString(), visited);
                            }
                        } else errors.append("Firefox history data could not be read.");
                    }
                }
                db.close();
            }
            QSqlDatabase::removeDatabase(connection);
        }
    } else if (sourceBrowser != "HTML bookmarks file" && sourceBrowser != "Firefox" &&
               historyCheck->isChecked()) {
        const QString historyPath = QDir(source).filePath("History");
        QTemporaryDir temp;
        const QString copyPath = temp.filePath("history-import.sqlite");
        if (!QFileInfo::exists(historyPath) || !QFile::copy(historyPath, copyPath)) {
            errors.append("Could not copy the Chromium History database. Close the source browser and retry.");
        } else {
            const QString connection = "arcane-import-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
            {
                QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connection);
                db.setDatabaseName(copyPath);
                if (!db.open()) {
                    errors.append("Could not open the Chromium history database: " + db.lastError().text());
                } else {
                    QSqlQuery query(db);
                    if (query.exec("SELECT title, url, last_visit_time FROM urls ORDER BY last_visit_time DESC LIMIT 2000")) {
                        while (query.next()) {
                            const qint64 chromeTime = query.value(2).toLongLong();
                            const qint64 unixMs = chromeTime / 1000 - 11644473600000LL;
                            const QString visited = QDateTime::fromMSecsSinceEpoch(unixMs).toString(Qt::ISODate);
                            appendHistory(query.value(0).toString(), query.value(1).toString(), visited);
                        }
                    } else errors.append("Chromium history records could not be read.");
                }
                db.close();
            }
            QSqlDatabase::removeDatabase(connection);
        }
    }

    QString importedSearchEngine;
    if (searchSettingsCheck->isChecked() && sourceBrowser != "HTML bookmarks file") {
        QString searchName;
        QString searchUrl;
        if (sourceBrowser == "Firefox") {
            QFile prefsFile(QDir(source).filePath("prefs.js"));
            if (prefsFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                const QString prefs = QString::fromUtf8(prefsFile.readAll());
                const QRegularExpression namePattern(
                    R"REGEX(user_pref\("browser\.search\.(?:selectedEngine|defaultenginename)",\s*"([^"]+)"\))REGEX");
                const auto nameMatch = namePattern.match(prefs);
                if (nameMatch.hasMatch()) searchName = nameMatch.captured(1);
            } else {
                errors.append("Firefox search preferences were not available.");
            }
        } else {
            QFile prefsFile(QDir(source).filePath("Preferences"));
            if (prefsFile.open(QIODevice::ReadOnly)) {
                QJsonParseError parseError;
                const QJsonDocument prefsDoc = QJsonDocument::fromJson(prefsFile.readAll(), &parseError);
                if (parseError.error == QJsonParseError::NoError && prefsDoc.isObject()) {
                    const QJsonObject provider = prefsDoc.object()
                        .value("default_search_provider_data").toObject()
                        .value("template_url_data").toObject();
                    searchName = provider.value("short_name").toString();
                    if (searchName.isEmpty()) searchName = provider.value("name").toString();
                    searchUrl = provider.value("url").toString();
                } else {
                    errors.append("The source browser's Preferences file was not valid JSON.");
                }
            } else {
                errors.append("The source browser's Preferences file could not be read.");
            }
        }
        const QString hint = (searchName + " " + searchUrl).toLower();
        if (hint.contains("google")) importedSearchEngine = "Google";
        else if (hint.contains("bing")) importedSearchEngine = "Bing";
        else if (hint.contains("duckduckgo")) importedSearchEngine = "DuckDuckGo";
        else if (hint.contains("brave")) importedSearchEngine = "Brave Search";
        if (!importedSearchEngine.isEmpty()) {
            settings.setValue("browser/searchEngine", importedSearchEngine);
            m_searchEngine = importedSearchEngine;
            for (QWebEngineView *view : findChildren<QWebEngineView *>())
                if (view && view->url().scheme() == "arcane")
                    view->setHtml(newTabHtml(m_darkTheme, m_searchEngine), QUrl("arcane://newtab"));
        } else {
            errors.append("The source search provider is not one of ARCANE's supported choices.");
        }
    }

    if (importedBookmarks > 0) settings.setValue("browser/bookmarks", savedBookmarks);
    if (importedHistory > 0) {
        while (savedHistory.size() > 2000) savedHistory.removeFirst();
        settings.setValue("browser/history", savedHistory);
    }
    QString summary = QString("Imported %1 bookmarks and %2 history entries.")
        .arg(importedBookmarks).arg(importedHistory);
    if (!importedSearchEngine.isEmpty())
        summary += "\nImported default search engine: " + importedSearchEngine + ".";
    if (!errors.isEmpty()) summary += "\n\nSome data could not be imported:\n• " + errors.join("\n• ");
    QMessageBox::information(this, "Browser import report", summary);
}

void MainWindow::showFirstRunTutorial(bool force)
{
    QSettings settings;
    if (!force && settings.value("onboarding/completed", false).toBool()) return;
    m_tutorialIndex = 0;
    if (m_contentStack && m_tutorialPage) m_contentStack->setCurrentWidget(m_tutorialPage);
    const QStringList pages = {
        "Welcome to ARCANE. Your browser is organised around workspaces, vertical tabs and a focused browsing area.",
        "Tabs and Split View. Use Ctrl+T for a tab, Ctrl+Shift+N for a private tab, and Ctrl+Shift+S to split the current tab.",
        "Notes and bookmarks. Notes live inside ARCANE, save automatically on this device and are separated by workspace.",
        "Privacy. Private tabs use a temporary profile and are excluded from saved history. Website permissions are requested when needed.",
        "Bring your browser with you. Import bookmarks and browsing history from supported browsers. Passwords, cookies and active sessions are intentionally not copied."
    };
    auto update = [this,pages] {
        const int i=qBound(0,m_tutorialIndex,pages.size()-1);
        m_tutorialHeading->setText(QStringList{"Welcome to ARCANE","Tabs & Split View","Notes & bookmarks","Privacy controls","Import your data"}.value(i));
        m_tutorialBody->setText(pages.value(i));
        m_tutorialProgress->setText(QString("%1 / %2").arg(i+1,2,10,QChar('0')).arg(pages.size(),2,10,QChar('0')));
        m_tutorialPage->findChild<QPushButton*>("tutorialBack")->setEnabled(i>0);
        m_tutorialPage->findChild<QPushButton*>("tutorialNext")->setText(i==pages.size()-1?"Finish":"Continue");
    };
    update();
    auto *next=m_tutorialPage->findChild<QPushButton*>("tutorialNext");
    auto *back=m_tutorialPage->findChild<QPushButton*>("tutorialBack");
    auto *skip=m_tutorialPage->findChild<QPushButton*>("tutorialSkip");
    disconnect(next,nullptr,this,nullptr);disconnect(back,nullptr,this,nullptr);disconnect(skip,nullptr,this,nullptr);
    connect(next,&QPushButton::clicked,this,[this,update,pages]{
        if(m_tutorialIndex<pages.size()-1){++m_tutorialIndex;update();return;}
        QSettings().setValue("onboarding/completed",true);m_contentStack->setCurrentWidget(m_tabs);
    });
    connect(back,&QPushButton::clicked,this,[this,update]{m_tutorialIndex=qMax(0,m_tutorialIndex-1);update();});
    connect(skip,&QPushButton::clicked,this,[this]{QSettings().setValue("onboarding/completed",true);m_contentStack->setCurrentWidget(m_tabs);});
}


void MainWindow::switchWorkspace(const QString &name)
{
    if (name.trimmed().isEmpty()) return;
    m_currentWorkspace = name;
    QSettings settings;
    settings.setValue("browser/currentWorkspace", name);
    const ThemeDefinition workspaceTheme = ThemeManager::load(name);
    m_themeMode = workspaceTheme.appearance;
    const bool dark = m_themeMode == "System"
        ? QApplication::palette().color(QPalette::Window).lightness() < 128
        : m_themeMode == "Dark";
    setTheme(dark);
    int firstVisible = -1;
    for (int i = 0; i < m_tabs->count(); ++i) {
        QWidget *page = m_tabs->widget(i);
        const bool visible = page && page->property("workspace").toString() == name;
        m_tabs->tabBar()->setTabVisible(i, visible);
        if (visible && firstVisible < 0) firstVisible = i;
    }
    if (firstVisible >= 0) m_tabs->setCurrentIndex(firstVisible);
    else addTab();
    updateAddressBar();
    if (m_contentStack && m_notesPage && m_contentStack->currentWidget() == m_notesPage) refreshNotesList();
    if (m_contentStack && m_settingsPage && m_contentStack->currentWidget() == m_settingsPage) manageBrowserSettings();
    applyMemoryPolicy();
}



void MainWindow::loadFilterLists()
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString filterDir = QDir(dataDir).filePath("filters");
    QDir().mkpath(filterDir);
    const QString cachePath = QDir(filterDir).filePath("domain-filter-lists.txt");
    QFile cache(cachePath);
    if (cache.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_filterCache = QString::fromUtf8(cache.readAll());
        cache.close();
        m_requestBlocker->replaceFilterList(m_filterCache);
        if (m_privateRequestBlocker) m_privateRequestBlocker->replaceFilterList(m_filterCache);
    }

    QSettings settings;
    const QDateTime lastUpdate = settings.value("privacy/filterListsUpdated").toDateTime();
    if (lastUpdate.isValid() && lastUpdate.daysTo(QDateTime::currentDateTimeUtc()) < 7)
        return;

    const QStringList urls = {
        "https://easylist.to/easylist/easylist.txt",
        "https://easylist.to/easylist/easyprivacy.txt"
    };
    m_pendingFilterReplies = urls.size();
    m_filterUpdateBuffer.clear();
    m_filterUpdateHadError = false;
    for (const QString &url : urls) {
        QNetworkRequest request{QUrl(url)};
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
            QNetworkRequest::NoLessSafeRedirectPolicy);
        request.setTransferTimeout(20000);
        QNetworkReply *reply = m_networkManager->get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, cachePath] {
            if (reply->error() == QNetworkReply::NoError) {
                const QByteArray bytes = reply->readAll();
                if (!bytes.isEmpty()) {
                    m_filterUpdateBuffer += QString::fromUtf8(bytes) + "\n";
                }
            } else {
                m_filterUpdateHadError = true;
                statusBar()->showMessage("A filter list could not be updated; cached rules remain active.", 5000);
            }
            reply->deleteLater();
            --m_pendingFilterReplies;
            if (m_pendingFilterReplies <= 0 && !m_filterUpdateHadError &&
                !m_filterUpdateBuffer.trimmed().isEmpty()) {
                m_filterCache = m_filterUpdateBuffer;
                m_requestBlocker->replaceFilterList(m_filterCache);
                if (m_privateRequestBlocker) m_privateRequestBlocker->replaceFilterList(m_filterCache);
                QFile output(cachePath);
                if (output.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
                    output.write(m_filterCache.toUtf8());
                    output.close();
                    QSettings settings;
                    settings.setValue("privacy/filterListsUpdated", QDateTime::currentDateTimeUtc());
                    statusBar()->showMessage("Privacy filter lists updated.", 3500);
                }
            }
        });
    }
}


void MainWindow::customizeHomePage()
{
    QSettings settings;
    QVariantList links = settings.value("home/shortcuts").toList();
    QDialog dialog(this);
    dialog.setWindowTitle("Customize home page");
    dialog.resize(640, 420);
    auto *layout = new QVBoxLayout(&dialog);
    auto *list = new QListWidget(&dialog);
    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Add shortcut", &dialog);
    auto *edit = new QPushButton("Edit", &dialog);
    auto *remove = new QPushButton("Remove", &dialog);
    buttons->addWidget(add); buttons->addWidget(edit); buttons->addWidget(remove);
    layout->addWidget(new QLabel("Choose the sites that appear on new tabs.", &dialog));
    layout->addWidget(list, 1); layout->addLayout(buttons);
    auto refresh = [&] {
        list->clear();
        for (const QVariant &v : links) {
            const QVariantMap link = v.toMap();
            list->addItem(link.value("title").toString() + "  —  " + link.value("url").toString());
        }
    };
    refresh();
    connect(add, &QPushButton::clicked, &dialog, [&] {
        bool ok = false;
        const QString title = QInputDialog::getText(&dialog, "Shortcut title", "Name:", QLineEdit::Normal, {}, &ok).trimmed();
        if (!ok || title.isEmpty()) return;
        const QString input = QInputDialog::getText(&dialog, "Shortcut address", "Website URL:", QLineEdit::Normal, "https://", &ok).trimmed();
        if (!ok) return;
        QUrl url = QUrl::fromUserInput(input);
        if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http") || url.host().isEmpty()) {
            QMessageBox::warning(&dialog, "Invalid address", "Enter a valid HTTP or HTTPS website address.");
            return;
        }
        links.append(QVariantMap{{"title", title}, {"url", url.toString()}});
        settings.setValue("home/shortcuts", links);
        refresh();
    });
    connect(edit, &QPushButton::clicked, &dialog, [&] {
        const int row = list->currentRow();
        if (row < 0 || row >= links.size()) return;
        QVariantMap link = links[row].toMap();
        bool ok = false;
        const QString title = QInputDialog::getText(&dialog, "Shortcut title", "Name:",
            QLineEdit::Normal, link.value("title").toString(), &ok).trimmed();
        if (!ok || title.isEmpty()) return;
        const QString input = QInputDialog::getText(&dialog, "Shortcut address", "Website URL:",
            QLineEdit::Normal, link.value("url").toString(), &ok).trimmed();
        if (!ok) return;
        const QUrl url = QUrl::fromUserInput(input);
        if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http") || url.host().isEmpty()) {
            QMessageBox::warning(&dialog, "Invalid address", "Enter a valid HTTP or HTTPS website address.");
            return;
        }
        link["title"] = title;
        link["url"] = url.toString();
        links[row] = link;
        settings.setValue("home/shortcuts", links);
        refresh(); list->setCurrentRow(row);
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        const int row = list->currentRow();
        if (row < 0 || row >= links.size()) return;
        links.removeAt(row);
        settings.setValue("home/shortcuts", links);
        refresh();
    });
    dialog.exec();
    syncSidebarFavorites();
    for (QWebEngineView *view : findChildren<QWebEngineView *>())
        if (view && view->url().scheme() == "arcane")
            view->setHtml(newTabHtml(m_darkTheme, m_searchEngine), QUrl("arcane://newtab"));
}


void MainWindow::buildTutorialWorkspace(QWidget *parent)
{
    auto *root=new QVBoxLayout(parent);root->setContentsMargins(60,45,60,35);
    auto *card=new QFrame(parent);card->setObjectName("tutorialCard");card->setMaximumWidth(760);
    auto *layout=new QVBoxLayout(card);layout->setContentsMargins(38,34,38,30);
    auto *eyebrow=new QLabel("ARCANE · QUICK TOUR",card);eyebrow->setObjectName("sectionLabel");
    m_tutorialProgress=new QLabel("01 / 05",card);m_tutorialProgress->setStyleSheet("background:transparent;color:#9993a3;font-size:11px;font-weight:700;");
    m_tutorialHeading=new QLabel("Welcome to ARCANE",card);m_tutorialHeading->setWordWrap(true);m_tutorialHeading->setStyleSheet("background:transparent;font-size:28px;font-weight:750;");
    m_tutorialBody=new QLabel(card);m_tutorialBody->setWordWrap(true);m_tutorialBody->setMinimumHeight(130);m_tutorialBody->setAlignment(Qt::AlignTop|Qt::AlignLeft);m_tutorialBody->setStyleSheet("background:transparent;font-size:16px;");
    auto *buttons=new QHBoxLayout;auto *skip=new QPushButton("Skip tour",card);skip->setObjectName("tutorialSkip");
    auto *back=new QPushButton("Back",card);back->setObjectName("tutorialBack");auto *next=new QPushButton("Continue",card);next->setObjectName("tutorialNext");next->setDefault(true);
    buttons->addWidget(skip);buttons->addStretch();buttons->addWidget(back);buttons->addWidget(next);
    layout->addWidget(eyebrow);layout->addWidget(m_tutorialProgress);layout->addSpacing(18);layout->addWidget(m_tutorialHeading);layout->addSpacing(10);layout->addWidget(m_tutorialBody,1);layout->addStretch();layout->addLayout(buttons);
    root->addWidget(card,0,Qt::AlignHCenter|Qt::AlignVCenter);root->addStretch();
}

void MainWindow::buildSettingsWorkspace(QWidget *parent)
{
    auto *root=new QVBoxLayout(parent);root->setContentsMargins(38,28,38,28);root->setSpacing(16);
    auto *top=new QHBoxLayout;auto *titles=new QVBoxLayout;
    auto *heading=new QLabel("Settings",parent);heading->setStyleSheet("font-size:26px;font-weight:750;background:transparent;");
    auto *sub=new QLabel("Personalise ARCANE. Theme changes are saved per workspace.",parent);sub->setStyleSheet("color:#9993a3;background:transparent;");
    titles->addWidget(heading);titles->addWidget(sub);top->addLayout(titles);top->addStretch();
    auto *back=new QPushButton("←  Back to browser",parent);back->setObjectName("navItem");top->addWidget(back);
    connect(back,&QPushButton::clicked,this,[this]{m_contentStack->setCurrentWidget(m_tabs);});root->addLayout(top);
    auto *content=new QWidget(parent);auto *form=new QFormLayout(content);form->setVerticalSpacing(16);form->setHorizontalSpacing(20);
    auto *search=new QComboBox(content);search->setObjectName("settingsSearch");search->addItems({"Google","Bing","DuckDuckGo","Brave Search"});search->setCurrentText(m_searchEngine);
    auto *preset=new QComboBox(content);preset->setObjectName("settingsPreset");for(const auto &t:ThemeManager::presets())preset->addItem(t.name,t.id);preset->addItem("Custom","custom");
    auto *appearance=new QComboBox(content);appearance->setObjectName("settingsAppearance");appearance->addItems({"Dark","Light","System"});
    auto *name=new QLineEdit(content);name->setObjectName("settingsThemeName");
    QVector<QPushButton*> colorButtons;auto *colorRow=new QWidget(content);auto *colorLayout=new QHBoxLayout(colorRow);colorLayout->setContentsMargins(0,0,0,0);for(int i=0;i<3;++i){auto *button=new QPushButton(colorRow);button->setMinimumHeight(34);colorButtons.append(button);colorLayout->addWidget(button,1);}
    auto *angle=new QSlider(Qt::Horizontal,content);angle->setObjectName("settingsAngle");angle->setRange(0,360);
    auto *grain=new QSlider(Qt::Horizontal,content);grain->setObjectName("settingsGrain");grain->setRange(0,12);auto *glass=new QSlider(Qt::Horizontal,content);glass->setObjectName("settingsGlass");glass->setRange(0,60);
    auto *preview=new QLabel("ARCANE · Your tabs, spaces and ideas.",content);preview->setObjectName("settingsPreview");preview->setMinimumHeight(100);preview->setAlignment(Qt::AlignCenter);preview->setWordWrap(true);
    preview->setStyleSheet("border-radius:16px;padding:20px;font-size:18px;font-weight:700;");
    auto *files=new QHBoxLayout;auto *import=new QPushButton("Import theme…",content);auto *exportButton=new QPushButton("Export theme…",content);files->addWidget(import);files->addWidget(exportButton);files->addStretch();
    auto *apply=new QPushButton("Save theme for this workspace",content);apply->setObjectName("sideAction");
    form->addRow("Search engine",search);form->addRow("Theme preset",preset);form->addRow("Appearance",appearance);form->addRow("Theme name",name);form->addRow("Gradient colours",colorRow);form->addRow("Gradient direction",angle);form->addRow("Grain texture",grain);form->addRow("Glass intensity",glass);
    root->addWidget(content,0);root->addWidget(preview);root->addLayout(files);root->addWidget(apply,0,Qt::AlignLeft);root->addStretch();

    auto draft=std::make_shared<ThemeDefinition>(ThemeManager::load(m_currentWorkspace));
    auto load=[draft,name,appearance,angle,grain,glass,preset,colorButtons](const ThemeDefinition &theme){
        *draft=theme;
        const QSignalBlocker b1(name),b2(appearance),b3(angle),b4(grain),b5(glass),b6(preset);
        name->setText(theme.name);appearance->setCurrentText(theme.appearance);
        angle->setValue(theme.gradientAngle);grain->setValue(theme.grain);glass->setValue(theme.glass);
        const int i=preset->findData(theme.id);preset->setCurrentIndex(i>=0?i:preset->count()-1);
        while(draft->gradientStops.size()<3)draft->gradientStops.append(draft->gradientStops.last());
        for(int i=0;i<3;++i){const QString color=draft->gradientStops.value(i);colorButtons[i]->setText(color);colorButtons[i]->setStyleSheet("background:"+color+";border:1px solid rgba(128,128,128,100);border-radius:8px;color:transparent;");}
    };
    auto previewUpdate=[draft,name,appearance,angle,grain,glass,preview]{
        draft->name=name->text().trimmed().isEmpty()?"Custom":name->text().trimmed();
        draft->appearance=appearance->currentText();draft->gradientAngle=angle->value();
        draft->grain=grain->value();draft->glass=glass->value();
        const bool dark=draft->appearance=="System"?(QApplication::palette().color(QPalette::Window).lightness()<128):draft->appearance=="Dark";
        const auto p=ThemeManager::palette(*draft,dark);
        preview->setStyleSheet("background:"+ThemeManager::gradientStyle(*draft,dark)+";color:"+p.text+";border:1px solid "+p.border+";border-radius:16px;padding:20px;font-size:18px;font-weight:700;");
    };
    load(*draft);previewUpdate();
    connect(search,&QComboBox::currentTextChanged,this,[this](const QString &v){
        m_searchEngine=v;QSettings().setValue("browser/searchEngine",v);
        if(m_address)m_address->setPlaceholderText(QString("Search %1 or enter an address").arg(v));
    });
    connect(preset,qOverload<int>(&QComboBox::currentIndexChanged),this,[draft,load,previewUpdate,preset](int i){
        if(i<0)return;for(const auto &t:ThemeManager::presets())if(t.id==preset->itemData(i).toString()){load(t);previewUpdate();break;}
    });
    connect(appearance,&QComboBox::currentTextChanged,this,[previewUpdate]{previewUpdate();});
    connect(name,&QLineEdit::textChanged,this,[draft,previewUpdate]{draft->id="custom";previewUpdate();});
    connect(angle,&QSlider::valueChanged,this,[draft,previewUpdate]{draft->id="custom";previewUpdate();});
    connect(grain,&QSlider::valueChanged,this,[draft,previewUpdate]{draft->id="custom";previewUpdate();});
    connect(glass,&QSlider::valueChanged,this,[draft,previewUpdate]{draft->id="custom";previewUpdate();});
    for(int i=0;i<3;++i)connect(colorButtons[i],&QPushButton::clicked,this,[this,draft,previewUpdate,colorButtons,i]{
        const QColor chosen=QColorDialog::getColor(QColor(draft->gradientStops.value(i)),this,"Choose gradient colour");
        if(!chosen.isValid())return;draft->id="custom";draft->gradientStops[i]=chosen.name(QColor::HexRgb);
        colorButtons[i]->setText(draft->gradientStops[i]);colorButtons[i]->setStyleSheet("background:"+draft->gradientStops[i]+";border:1px solid rgba(128,128,128,100);border-radius:8px;color:transparent;");previewUpdate();
    });
    connect(apply,&QPushButton::clicked,this,[this,draft,name]{
        draft->name=name->text().trimmed().isEmpty()?"Custom":name->text().trimmed();
        ThemeManager::save(m_currentWorkspace,*draft);setThemeMode(draft->appearance);
        statusBar()->showMessage("Theme saved for "+m_currentWorkspace,2500);
    });
    connect(import,&QPushButton::clicked,this,[draft,load,previewUpdate,parent]{
        const QString path=QFileDialog::getOpenFileName(parent,"Import ARCANE theme",QString(),"ARCANE theme (*.json)");
        if(path.isEmpty())return;QFile f(path);if(!f.open(QIODevice::ReadOnly))return;
        const auto doc=QJsonDocument::fromJson(f.readAll());ThemeDefinition theme;QString error;
        if(!doc.isObject()||!ThemeManager::fromJson(doc.object(),&theme,&error)){QMessageBox::warning(parent,"Invalid theme",error);return;}
        load(theme);previewUpdate();
    });
    connect(exportButton,&QPushButton::clicked,this,[draft,name,parent]{
        draft->name=name->text().trimmed().isEmpty()?"Custom":name->text().trimmed();
        const QString path=QFileDialog::getSaveFileName(parent,"Export ARCANE theme",draft->name+".json","ARCANE theme (*.json)");
        if(path.isEmpty())return;QFile f(path);if(f.open(QIODevice::WriteOnly|QIODevice::Truncate))
            f.write(QJsonDocument(ThemeManager::toJson(*draft)).toJson(QJsonDocument::Indented));
    });
}

void MainWindow::manageBrowserSettings()
{
    if(!m_contentStack)return;
    if(m_settingsPage){m_contentStack->removeWidget(m_settingsPage);m_settingsPage->deleteLater();}
    m_settingsPage=new QWidget(m_contentStack);
    m_contentStack->addWidget(m_settingsPage);
    buildSettingsWorkspace(m_settingsPage);
    m_contentStack->setCurrentWidget(m_settingsPage);
}

void MainWindow::showPrivacySettings()
{
    QSettings settings;
    QDialog dialog(this);
    dialog.setWindowTitle("ARCANE Privacy");
    dialog.resize(660, 540);
    auto *layout = new QVBoxLayout(&dialog);
    auto *blocking = new QCheckBox("Block known advertising and tracking domains", &dialog);
    blocking->setChecked(settings.value("privacy/adBlockingEnabled", true).toBool());
    auto *detail = new QLabel(
        "ARCANE loads EasyList and EasyPrivacy domain rules over HTTPS and caches them locally. "
        "The current engine supports domain-based blocking rules; cosmetic page filters and every "
        "advanced filter syntax are not supported yet. Filter-list hosts will see a request when lists update.",
        &dialog);
    detail->setWordWrap(true);
    auto *status = new QLabel(&dialog);
    const QDateTime updated = settings.value("privacy/filterListsUpdated").toDateTime();
    status->setText(updated.isValid()
        ? "Last filter update: " + updated.toLocalTime().toString(Qt::ISODate)
        : "Filter lists have not completed their first update yet.");
    auto *update = new QPushButton("Update filter lists now", &dialog);
    auto *clearData = new QPushButton("Clear regular-profile cookies and cache", &dialog);
    auto *siteHost = new QLineEdit(&dialog);
    siteHost->setPlaceholderText("example.com");
    if (currentView() && !currentView()->url().host().isEmpty())
        siteHost->setText(currentView()->url().host());
    auto *allowSite = new QPushButton("Allow this website", &dialog);
    auto *allowedSites = new QListWidget(&dialog);
    auto *removeAllowedSite = new QPushButton("Remove selected exception", &dialog);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    layout->addWidget(blocking);
    layout->addWidget(detail);
    layout->addWidget(status);
    layout->addWidget(update);
    layout->addWidget(new QLabel("Sites allowed through the blocker (including subdomains):", &dialog));
    layout->addWidget(siteHost);
    layout->addWidget(allowSite);
    layout->addWidget(allowedSites, 1);
    layout->addWidget(removeAllowedSite);
    layout->addWidget(clearData);
    layout->addWidget(buttons);
    connect(blocking, &QCheckBox::toggled, &dialog, [this](bool enabled) {
        QSettings s;
        s.setValue("privacy/adBlockingEnabled", enabled);
        if (m_requestBlocker) m_requestBlocker->setEnabled(enabled);
        if (m_privateRequestBlocker) m_privateRequestBlocker->setEnabled(enabled);
    });
    auto refreshAllowedSites = [&] {
        allowedSites->clear();
        const QStringList hosts = settings.value("privacy/allowedHosts").toStringList();
        for (const QString &host : hosts) allowedSites->addItem(host);
    };
    refreshAllowedSites();
    connect(allowSite, &QPushButton::clicked, &dialog, [this, siteHost, &settings, &dialog, refreshAllowedSites] {
        QString input = siteHost->text().trimmed();
        if (input.isEmpty()) return;
        QUrl url = input.contains("://") ? QUrl(input) : QUrl("https://" + input);
        const QString host = url.host().toLower();
        if (!url.isValid() || host.isEmpty() ||
            (url.scheme() != "http" && url.scheme() != "https") ||
            !url.userInfo().isEmpty() || host.contains(' ') || host.contains('/')) {
            QMessageBox::warning(&dialog, "Invalid site", "Enter a website host such as example.com.");
            return;
        }
        QStringList hosts = settings.value("privacy/allowedHosts").toStringList();
        if (!hosts.contains(host)) hosts.append(host);
        settings.setValue("privacy/allowedHosts", hosts);
        if (m_requestBlocker) m_requestBlocker->setUserAllowedHosts(hosts);
        if (m_privateRequestBlocker) m_privateRequestBlocker->setUserAllowedHosts(hosts);
        siteHost->clear();
        refreshAllowedSites();
    });
    connect(removeAllowedSite, &QPushButton::clicked, &dialog, [this, allowedSites, &settings, refreshAllowedSites] {
        if (!allowedSites->currentItem()) return;
        QStringList hosts = settings.value("privacy/allowedHosts").toStringList();
        hosts.removeAll(allowedSites->currentItem()->text());
        settings.setValue("privacy/allowedHosts", hosts);
        if (m_requestBlocker) m_requestBlocker->setUserAllowedHosts(hosts);
        if (m_privateRequestBlocker) m_privateRequestBlocker->setUserAllowedHosts(hosts);
        refreshAllowedSites();
    });
    connect(update, &QPushButton::clicked, &dialog, [this, status] {
        QSettings s;
        s.remove("privacy/filterListsUpdated");
        m_filterCache.clear();
        loadFilterLists();
        status->setText("Filter lists update requested. The cached rules remain active until new lists arrive.");
    });
    connect(clearData, &QPushButton::clicked, &dialog, [this, &dialog] {
        if (QMessageBox::question(&dialog, "Clear website data",
            "Remove stored cookies and cached files for the regular browser profile? You may be signed out of websites.") != QMessageBox::Yes)
            return;
        if (m_regularProfile) {
            m_regularProfile->cookieStore()->deleteAllCookies();
            m_regularProfile->clearHttpCache();
        }
        statusBar()->showMessage("Regular-profile cookies and cache cleared.", 4000);
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
    dialog.exec();
}

void MainWindow::manageSitePermissions()
{
    QSettings settings;
    QDialog dialog(this);
    dialog.setWindowTitle("Site permissions");
    dialog.resize(650, 430);
    auto *layout = new QVBoxLayout(&dialog);
    auto *list = new QListWidget(&dialog);
    auto *buttons = new QHBoxLayout;
    auto *revoke = new QPushButton("Revoke selected", &dialog);
    auto *clear = new QPushButton("Clear all decisions", &dialog);
    buttons->addWidget(revoke);
    buttons->addWidget(clear);
    layout->addWidget(list, 1);
    layout->addLayout(buttons);
    auto featureName = [](int id) {
        switch (static_cast<QWebEnginePage::Feature>(id)) {
        case QWebEnginePage::Geolocation: return QString("Location");
        case QWebEnginePage::MediaAudioCapture: return QString("Microphone");
        case QWebEnginePage::MediaVideoCapture: return QString("Camera");
        case QWebEnginePage::MediaAudioVideoCapture: return QString("Camera and microphone");
        case QWebEnginePage::DesktopVideoCapture: return QString("Screen sharing");
        case QWebEnginePage::DesktopAudioVideoCapture: return QString("Screen and system audio");
        case QWebEnginePage::Notifications: return QString("Notifications");
        default: return QString("Other permission");
        }
    };
    auto refresh = [&] {
        list->clear();
        const QString prefix = "sitePermissions/";
        for (const QString &key : settings.allKeys()) {
            if (!key.startsWith(prefix)) continue;
            const QString rest = key.mid(prefix.size());
            const int slash = rest.lastIndexOf('/');
            if (slash < 0) continue;
            bool ok = false;
            const int feature = rest.mid(slash + 1).toInt(&ok);
            if (!ok) continue;
            const QUrl origin(rest.left(slash));
            if (!origin.isValid() || origin.host().isEmpty()) continue;
            const bool allowed = settings.value(key).toBool();
            auto *item = new QListWidgetItem(origin.toString() + "  ·  " + featureName(feature) +
                "  ·  " + (allowed ? "Allowed" : "Blocked"));
            item->setData(Qt::UserRole, key);
            list->addItem(item);
        }
        if (list->count() == 0)
            list->addItem("No saved website permission decisions yet.");
    };
    auto revokeDecision = [&](const QString &key) {
        const QString rest = key.mid(QString("sitePermissions/").size());
        const int slash = rest.lastIndexOf('/');
        if (slash < 0) return;
        const QUrl origin(rest.left(slash));
        if (!origin.isValid() || origin.host().isEmpty()) return;
        bool ok = false;
        const int featureId = rest.mid(slash + 1).toInt(&ok);
        if (!ok) return;
        const auto feature = static_cast<QWebEnginePage::Feature>(featureId);
        for (QWebEngineView *view : findChildren<QWebEngineView *>()) {
            if (view && view->page())
                view->page()->setFeaturePermission(origin, feature, QWebEnginePage::PermissionDeniedByUser);
        }
        settings.remove(key);
    };
    refresh();
    connect(revoke, &QPushButton::clicked, &dialog, [&] {
        if (!list->currentItem()) return;
        const QString key = list->currentItem()->data(Qt::UserRole).toString();
        if (key.isEmpty()) return;
        revokeDecision(key);
        refresh();
    });
    connect(clear, &QPushButton::clicked, &dialog, [&] {
        if (QMessageBox::question(&dialog, "Clear permissions",
            "Remove all saved site permission decisions? Websites will ask again.") != QMessageBox::Yes) return;
        const QStringList keys = settings.allKeys();
        for (const QString &key : keys)
            if (key.startsWith("sitePermissions/")) revokeDecision(key);
        refresh();
    });
    dialog.exec();
}

void MainWindow::manageWorkspaces()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Manage workspaces");
    dialog.resize(420, 360);
    auto *layout = new QVBoxLayout(&dialog);
    auto *list = new QListWidget(&dialog);
    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("New", &dialog);
    auto *rename = new QPushButton("Rename", &dialog);
    auto *remove = new QPushButton("Delete", &dialog);
    buttons->addWidget(add); buttons->addWidget(rename); buttons->addWidget(remove);
    layout->addWidget(list, 1); layout->addLayout(buttons);
    auto refresh = [&] {
        list->clear();
        for (int i = 0; i < m_workspaceSelector->count(); ++i)
            list->addItem(m_workspaceSelector->itemText(i));
        const int current = m_workspaceSelector->findText(m_currentWorkspace);
        if (current >= 0) list->setCurrentRow(current);
    };
    refresh();
    connect(add, &QPushButton::clicked, &dialog, [&] {
        bool ok = false;
        const QString name = QInputDialog::getText(&dialog, "New workspace", "Workspace name:",
            QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        if (m_workspaceSelector->findText(name, Qt::MatchFixedString) >= 0) {
            QMessageBox::information(&dialog, "Already exists", "A workspace with that name already exists.");
            return;
        }
        m_workspaceSelector->addItem(name);
        QSettings settings;
        QStringList names = settings.value("browser/workspaces").toStringList();
        names.append(name);
        settings.setValue("browser/workspaces", names);
        m_workspaceSelector->setCurrentText(name);
        refresh();
    });
    connect(rename, &QPushButton::clicked, &dialog, [&] {
        const int row = list->currentRow();
        if (row < 0 || row >= m_workspaceSelector->count()) return;
        const QString oldName = m_workspaceSelector->itemText(row);
        bool ok = false;
        const QString newName = QInputDialog::getText(&dialog, "Rename workspace", "New name:",
            QLineEdit::Normal, oldName, &ok).trimmed();
        if (!ok || newName.isEmpty() || newName == oldName) return;
        if (m_workspaceSelector->findText(newName, Qt::MatchFixedString) >= 0) {
            QMessageBox::information(&dialog, "Already exists", "A workspace with that name already exists.");
            return;
        }
        m_workspaceSelector->setItemText(row, newName);
        for (int i = 0; i < m_tabs->count(); ++i) {
            QWidget *tab = m_tabs->widget(i);
            if (tab && tab->property("workspace").toString() == oldName)
                tab->setProperty("workspace", newName);
        }
        if (m_currentWorkspace == oldName) m_currentWorkspace = newName;
        QSettings settings;
        QStringList names = settings.value("browser/workspaces").toStringList();
        names.replaceInStrings(oldName, newName);
        settings.setValue("browser/workspaces", names);
        if (settings.value("browser/currentWorkspace").toString() == oldName)
            settings.setValue("browser/currentWorkspace", newName);
        refresh();
        switchWorkspace(m_currentWorkspace);
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        const int row = list->currentRow();
        if (row < 0 || row >= m_workspaceSelector->count()) return;
        if (m_workspaceSelector->count() <= 1) {
            QMessageBox::information(&dialog, "Workspace required", "ARCANE must keep at least one workspace.");
            return;
        }
        const QString name = m_workspaceSelector->itemText(row);
        if (QMessageBox::question(&dialog, "Delete workspace",
            "Delete " + name + "? Its tabs will be moved to another workspace.") != QMessageBox::Yes) return;
        const QString target = m_workspaceSelector->itemText(row == 0 ? 1 : 0);
        QSettings settings;
        for (int i = 0; i < m_tabs->count(); ++i) {
            QWidget *tab = m_tabs->widget(i);
            if (tab && tab->property("workspace").toString() == name)
                tab->setProperty("workspace", target);
        }
        m_workspaceSelector->removeItem(row);
        QStringList names = settings.value("browser/workspaces").toStringList();
        names.removeAll(name);
        settings.setValue("browser/workspaces", names);
        if (m_currentWorkspace == name) m_currentWorkspace = target;
        settings.setValue("browser/currentWorkspace", m_currentWorkspace);
        refresh();
        switchWorkspace(m_currentWorkspace);
    });
    dialog.exec();
}

void MainWindow::createWorkspace()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, "New workspace",
        "Workspace name:", QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || name.isEmpty()) return;
    for (int i = 0; i < m_workspaceSelector->count(); ++i)
        if (m_workspaceSelector->itemText(i).compare(name, Qt::CaseInsensitive) == 0) {
            m_workspaceSelector->setCurrentIndex(i);
            return;
        }
    m_workspaceSelector->addItem(name);
    QSettings settings;
    QStringList workspaces = settings.value("browser/workspaces").toStringList();
    workspaces.append(name);
    settings.setValue("browser/workspaces", workspaces);
    m_workspaceSelector->setCurrentText(name);
}


void MainWindow::setThemeMode(const QString &mode)
{
    m_themeMode = mode;
    ThemeDefinition theme = ThemeManager::load(m_currentWorkspace);
    theme.appearance = mode;
    ThemeManager::save(m_currentWorkspace, theme);
    QSettings settings;
    settings.setValue("appearance/mode", mode);
    const bool dark = mode == "System"
        ? QApplication::palette().color(QPalette::Window).lightness() < 128
        : mode == "Dark";
    setTheme(dark);
}

void MainWindow::toggleSidebar()
{
    const int start = m_sidebar->width();
    const int end = start > 80 ? 0 : 252;
    if (end > 0) m_sidebar->setVisible(true);
    auto *animation = new QPropertyAnimation(m_sidebar, "minimumWidth", this);
    animation->setDuration(260);
    animation->setEasingCurve(QEasingCurve::InOutCubic);
    animation->setStartValue(start);
    animation->setEndValue(end);
    auto *maximum = new QPropertyAnimation(m_sidebar, "maximumWidth", this);
    maximum->setDuration(260);
    maximum->setEasingCurve(QEasingCurve::InOutCubic);
    maximum->setStartValue(start);
    maximum->setEndValue(end);
    connect(animation, &QPropertyAnimation::finished, this, [this, end] {
        m_sidebar->setVisible(end != 0);
        m_sidebar->setMinimumWidth(end);
        m_sidebar->setMaximumWidth(end);
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
    maximum->start(QAbstractAnimation::DeleteWhenStopped);
}
