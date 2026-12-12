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

private:
    QWidget *m_sidebar = nullptr;
    QWidget *m_central = nullptr;
    QTabWidget *m_tabs = nullptr;
    QLineEdit *m_address = nullptr;
    QComboBox *m_workspaceSelector = nullptr;
    QListWidget *m_sidebarTabList = nullptr;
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
