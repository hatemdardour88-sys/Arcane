#pragma once

#include <QMainWindow>
#include <QUrl>
#include <QPair>
#include <QVector>
#include <QTimer>
#include <QPointer>
#include <QWebEngineDownloadRequest>
#include "ThemeManager.h"

class QLineEdit;
class QComboBox;
class QListWidget;
class QTabWidget;
class QToolButton;
class QWidget;
class QWebEngineView;
class QStackedWidget;
class QTextEdit;
class QSlider;
class QLabel;
class QWebEngineProfile;
class QCloseEvent;
class QWebEngineNewWindowRequest;
class QWebEngineFullScreenRequest;
class QWebEngineDesktopMediaRequest;
class QNetworkAccessManager;
class BasicRequestBlocker;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;

private:
    QWidget *m_sidebar = nullptr;
    QWidget *m_central = nullptr;
    QTabWidget *m_tabs = nullptr;
    QStackedWidget *m_contentStack = nullptr;
    QWidget *m_notesPage = nullptr;
    QWidget *m_settingsPage = nullptr;
    QWidget *m_tutorialPage = nullptr;
    QLabel *m_tutorialHeading = nullptr;
    QLabel *m_tutorialBody = nullptr;
    QLabel *m_tutorialProgress = nullptr;
    int m_tutorialIndex = 0;
    QListWidget *m_notesList = nullptr;
    QComboBox *m_notesFolderFilter = nullptr;
    QComboBox *m_noteFolderSelector = nullptr;
    QLineEdit *m_notesSearch = nullptr;
    QLineEdit *m_notesTitle = nullptr;
    QTextEdit *m_notesEditor = nullptr;
    QString m_selectedNoteId;
    bool m_showNotesTrash = false;
    QLineEdit *m_address = nullptr;
    QToolButton *m_securityIndicator = nullptr;
    QComboBox *m_workspaceSelector = nullptr;
    QListWidget *m_sidebarTabList = nullptr;
    QWidget *m_sidebarFavorites = nullptr;
    QString m_currentWorkspace = "Personal";
    QString m_searchEngine = "Google";
    QToolButton *m_themeButton = nullptr;
    bool m_darkTheme = true;
    QString m_themeMode = "Dark";
    QVector<QPair<QUrl, QString>> m_closedTabs;
    QTimer *m_memoryPolicyTimer = nullptr;
    QWebEngineProfile *m_regularProfile = nullptr;
    QWebEngineProfile *m_privateProfile = nullptr;
    QVector<QPointer<QWebEngineDownloadRequest>> m_activeDownloads;
    BasicRequestBlocker *m_requestBlocker = nullptr;
    BasicRequestBlocker *m_privateRequestBlocker = nullptr;
    QNetworkAccessManager *m_networkManager = nullptr;
    int m_pendingFilterReplies = 0;
    QString m_filterCache;
    QString m_filterUpdateBuffer;
    bool m_filterUpdateHadError = false;

    void buildInterface();
    void syncSidebarTabs();
    void syncSidebarFavorites();
    void addTab(const QUrl &url = QUrl("arcane://newtab"), bool privateMode = false);
    void addPrivateTab();
    void closeCurrentTab();
    void reopenLastClosedTab();
    void navigateCurrentTab();
    void updateAddressBar();
    void setTheme(bool dark);
    void setThemeMode(const QString &mode);
    void toggleSidebar();
    QWebEngineView *currentView() const;
    void toggleSplitView();
    void applyMemoryPolicy();
    void showNotesManager();
    void buildNotesWorkspace(QWidget *parent);
    void buildSettingsWorkspace(QWidget *parent);
    void buildTutorialWorkspace(QWidget *parent);
    void refreshNotesList();
    void showBookmarksManager();
    void showHistoryManager();
    void showDownloadsManager();
    void importBookmarksHtml();
    void importBrowserData();
    void manageWorkspaces();
    void manageSitePermissions();
    void showPrivacySettings();
    void manageBrowserSettings();
    void customizeHomePage();
    void loadFilterLists();
    void showFirstRunTutorial(bool force = false);
    void switchWorkspace(const QString &name);
    void createWorkspace();
    void handleDownload(QWebEngineDownloadRequest *download, bool privateMode = false);
    void cleanupPrivateSession();
    void handleDesktopMediaRequest(const QWebEngineDesktopMediaRequest &request);
    void handleFullScreenRequest(QWebEngineFullScreenRequest request);
    void handleNewWindowRequest(QWebEngineNewWindowRequest &request, QWidget *sourceTab);
    void saveSession();
    bool restoreSession();
    void recordHistory(const QUrl &url, const QString &title, bool privateMode);
    QUrl resolveInput(const QString &input) const;
};
