#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QModelIndex>
#include <QString>

class QAction;
class QAbstractItemModel;
class QLabel;
class QListView;
class QPlainTextEdit;
class QPushButton;
class RepositorySidebar;
class QSplitter;
class QStackedWidget;
class QTabBar;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // 主窗口中心区域页面
    enum Page {
        ChangesPage = 0,
        HistoryPage,
        BranchesPage,
        SettingsPage
    };
    Q_ENUM(Page)

    // 创建主窗口并初始化基础布局
    explicit MainWindow(QWidget* parent = nullptr);

    // 释放主窗口持有的 Qt 子对象
    ~MainWindow() override;

    // 设置左侧仓库列表模型
    void setRepositoryModel(QAbstractItemModel* model);

    // 返回左侧仓库列表模型
    QAbstractItemModel* repositoryModel() const;

    // 设置工作区文件变更列表模型
    void setFileChangeModel(QAbstractItemModel* model);

    // 返回工作区文件变更列表模型
    QAbstractItemModel* fileChangeModel() const;

    // 设置提交历史列表模型
    void setCommitHistoryModel(QAbstractItemModel* model);

    // 返回提交历史列表模型
    QAbstractItemModel* commitHistoryModel() const;

    // 更新当前仓库标题和路径
    void setCurrentRepository(const QString& name, const QString& path = QString());

    // 返回当前仓库名称
    QString currentRepositoryName() const;

    // 返回当前仓库路径
    QString currentRepositoryPath() const;

    // 切换中心页面
    void setCurrentPage(Page page);

    // 返回当前中心页面
    Page currentPage() const;

    // 设置底部状态栏文本
    void setStatusMessage(const QString& message, int timeoutMs = 0);

    // 设置窗口忙碌状态
    void setBusy(bool busy);

    // 返回窗口是否处于忙碌状态
    bool isBusy() const;

signals:
    // 请求打开本地仓库
    void openRepositoryRequested();

    // 请求克隆远程仓库
    void cloneRepositoryRequested();

    // 请求刷新当前仓库
    void refreshRequested();

    // 请求执行 fetch
    void fetchRequested();

    // 请求执行 pull
    void pullRequested();

    // 请求执行 push
    void pushRequested();

    // 请求提交当前暂存区
    void commitRequested(const QString& message);

    // 左侧仓库列表项被激活
    void repositoryActivated(const QModelIndex& index);

    // 文件变更列表项被激活
    void fileChangeActivated(const QModelIndex& index);

    // 提交历史列表项被激活
    void commitActivated(const QModelIndex& index);

    // 请求移除指定仓库
    void removeRepositoryRequested(const QModelIndex& index);

    // 请求收藏或取消收藏指定仓库
    void favoriteRepositoryRequested(const QModelIndex& index, bool favorite);

    // 当前页面发生变化
    void pageChanged(MainWindow::Page page);

private slots:
    // 处理页面标签切换
    void handlePageTabChanged(int index);

    // 处理提交按钮点击
    void handleCommitButtonClicked();

private:
    // 创建主窗口整体 UI
    void setupUi();

    // 创建主菜单和工具栏动作
    void setupActions();

    // 创建顶部工具栏
    void setupToolBar();

    // 创建中心布局
    void setupCentralArea();

    // 创建底部状态栏
    void setupStatusBar();

    // 创建左侧仓库栏
    QWidget* createRepositorySidebar();

    // 创建变更页面
    QWidget* createChangesPage();

    // 创建历史页面
    QWidget* createHistoryPage();

    // 创建分支页面
    QWidget* createBranchesPage();

    // 创建设置页面
    QWidget* createSettingsPage();

    // 更新仓库标题区域显示
    void updateRepositoryHeader();

    // 根据忙碌状态更新按钮可用性
    void updateBusyState();

private:
    // 打开本地仓库动作
    QAction* m_openRepositoryAction;

    // 克隆远程仓库动作
    QAction* m_cloneRepositoryAction;

    // 刷新仓库动作
    QAction* m_refreshAction;

    // fetch 同步动作
    QAction* m_fetchAction;

    // pull 同步动作
    QAction* m_pullAction;

    // push 同步动作
    QAction* m_pushAction;

    // 当前仓库名称标签
    QLabel* m_repositoryNameLabel;

    // 当前仓库路径标签
    QLabel* m_repositoryPathLabel;

    // 底部状态文本标签
    QLabel* m_statusLabel;

    // 底部忙碌状态标签
    QLabel* m_busyLabel;

    // 主区域左右分割器
    QSplitter* m_rootSplitter;

    // 左侧仓库侧边栏组件
    RepositorySidebar* m_repositorySidebar;

    // 中心页面标签
    QTabBar* m_pageTabs;

    // 中心页面栈
    QStackedWidget* m_pageStack;

    // 文件变更列表视图
    QListView* m_fileChangeListView;

    // 提交历史列表视图
    QListView* m_commitHistoryListView;

    // Diff 预览文本框
    QPlainTextEdit* m_diffPreview;

    // 提交详情文本框
    QPlainTextEdit* m_commitDetailView;

    // 提交信息输入框
    QPlainTextEdit* m_commitMessageEdit;

    // 提交按钮
    QPushButton* m_commitButton;

    // 当前仓库名称
    QString m_currentRepositoryName;

    // 当前仓库路径
    QString m_currentRepositoryPath;

    // 当前是否有后台任务运行
    bool m_busy;
};

#endif // MAINWINDOW_H
