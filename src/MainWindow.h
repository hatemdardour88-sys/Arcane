#pragma once

#include <QMainWindow>
#include <QUrl>
#include <QPair>
#include <QVector>

class QLineEdit;
class QTabWidget;
class QToolButton;
class QWidget;
class QWebEngineView;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QWidget *m_sidebar = nullptr;
    QWidget *m_central = nullptr;
    QTabWidget *m_tabs = nullptr;
    QLineEdit *m_address = nullptr;
    QToolButton *m_themeButton = nullptr;
    bool m_darkTheme = true;
    QVector<QPair<QUrl, QString>> m_closedTabs;

    void buildInterface();
    void addTab(const QUrl &url = QUrl("arcane://newtab"));
    void closeCurrentTab();
    void reopenLastClosedTab();
    void navigateCurrentTab();
    void updateAddressBar();
    void setTheme(bool dark);
    void toggleSidebar();
    QWebEngineView *currentView() const;
    void toggleSplitView();
    QUrl resolveInput(const QString &input) const;
};
