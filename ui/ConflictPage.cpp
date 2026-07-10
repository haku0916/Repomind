#include "ConflictPage.h"
#include "ConflictResolver.h"

#include <QAbstractItemModel>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QPushButton>
#include <QSizePolicy>
#include <QSplitter>
#include <QVBoxLayout>

ConflictPage::ConflictPage(QWidget* parent)
    : QWidget(parent),
      m_conflictListView(nullptr),
      m_conflictResolver(nullptr),
      m_splitter(nullptr),
      m_statusLabel(nullptr),
      m_refreshButton(nullptr)
{
    setupUi();
}

void ConflictPage::setModel(QAbstractItemModel* model)
{
    m_conflictListView->setModel(model);
}

QAbstractItemModel* ConflictPage::model() const
{
    return m_conflictListView->model();
}

QListView* ConflictPage::listView() const
{
    return m_conflictListView;
}

void ConflictPage::showConflictFile(const QString& repoPath, const QString& filePath)
{
    if (m_conflictResolver) {
        m_conflictResolver->loadFile(repoPath, filePath);
    }
}

ConflictResolver* ConflictPage::conflictResolver() const
{
    return m_conflictResolver;
}

QPushButton* ConflictPage::refreshButton() const
{
    return m_refreshButton;
}

void ConflictPage::onFileActivated(const QModelIndex& index)
{
    if (!index.isValid()) return;
    const QString filePath = index.data(Qt::DisplayRole).toString();
    if (!filePath.isEmpty()) {
        emit conflictFileSelected(filePath);
    }
}

void ConflictPage::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // 标题行
    auto* headerLayout = new QHBoxLayout;
    auto* titleLabel = new QLabel(tr("Conflicts"), this);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 1);
    titleLabel->setFont(titleFont);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #D83B01; font-weight: bold;"));

    m_refreshButton = new QPushButton(tr("Refresh"), this);

    headerLayout->addWidget(titleLabel);
    headerLayout->addWidget(m_statusLabel, 1);
    headerLayout->addWidget(m_refreshButton);

    // 左右分栏
    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->setChildrenCollapsible(false);

    // 左侧：冲突文件列表
    auto* leftPanel = new QWidget(m_splitter);
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    auto* listLabel = new QLabel(tr("Conflict Files"), leftPanel);
    m_conflictListView = new QListView(leftPanel);
    m_conflictListView->setAlternatingRowColors(true);
    m_conflictListView->setEditTriggers(QListView::NoEditTriggers);

    leftLayout->addWidget(listLabel);
    leftLayout->addWidget(m_conflictListView, 1);

    // 右侧：冲突编辑器（复用 ConflictResolver）
    m_conflictResolver = new ConflictResolver(m_splitter);

    m_splitter->addWidget(leftPanel);
    m_splitter->addWidget(m_conflictResolver);
    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 1);
    m_splitter->setSizes({260, 650});

    layout->addLayout(headerLayout);
    layout->addWidget(m_splitter, 1);

    // 信号
    connect(m_conflictListView, &QListView::activated,
            this, &ConflictPage::onFileActivated);
}
