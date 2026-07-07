#include "repositorysidebar.h"

#include "models/repositorylistmodel.h"

#include <QAbstractItemModel>
#include <QAction>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QPoint>
#include <QSortFilterProxyModel>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

RepositorySidebar::RepositorySidebar(QWidget* parent)
    : QWidget(parent),
    m_titleLabel(nullptr),
    m_emptyLabel(nullptr),
    m_filterEdit(nullptr),
    m_listView(nullptr),
    m_openButton(nullptr),
    m_cloneButton(nullptr),
    m_refreshButton(nullptr),
    m_contextMenu(nullptr),
    m_openAction(nullptr),
    m_cloneAction(nullptr),
    m_refreshAction(nullptr),
    m_removeAction(nullptr),
    m_favoriteAction(nullptr),
    m_proxyModel(new QSortFilterProxyModel(this)),
    m_emptyText(tr("No repositories")),
    m_busy(false)
{
    setupUi();
    setupActions();
    updateEmptyState();
    updateBusyState();
}

RepositorySidebar::~RepositorySidebar()
{
}

void RepositorySidebar::setRepositoryModel(QAbstractItemModel* model)
{
    if (m_proxyModel->sourceModel() == model) {
        return;
    }

    if (m_proxyModel->sourceModel()) {
        disconnect(m_proxyModel->sourceModel(), nullptr, this, nullptr);
    }

    m_proxyModel->setSourceModel(model);

    if (model) {
        connect(model, &QAbstractItemModel::rowsInserted,
                this, &RepositorySidebar::updateEmptyState);
        connect(model, &QAbstractItemModel::rowsRemoved,
                this, &RepositorySidebar::updateEmptyState);
        connect(model, &QAbstractItemModel::modelReset,
                this, &RepositorySidebar::updateEmptyState);
        connect(model, &QAbstractItemModel::layoutChanged,
                this, &RepositorySidebar::updateEmptyState);
    }

    updateEmptyState();
}

QAbstractItemModel* RepositorySidebar::repositoryModel() const
{
    return m_proxyModel->sourceModel();
}

QSortFilterProxyModel* RepositorySidebar::proxyModel() const
{
    return m_proxyModel;
}

QListView* RepositorySidebar::listView() const
{
    return m_listView;
}

void RepositorySidebar::setCurrentRepositoryIndex(const QModelIndex& sourceIndex)
{
    const QModelIndex proxyIndex = mapFromSourceIndex(sourceIndex);

    if (!proxyIndex.isValid()) {
        m_listView->clearSelection();
        m_listView->setCurrentIndex(QModelIndex());
        return;
    }

    m_listView->setCurrentIndex(proxyIndex);
}

QModelIndex RepositorySidebar::currentRepositoryIndex() const
{
    return mapToSourceIndex(m_listView->currentIndex());
}

void RepositorySidebar::setFilterText(const QString& text)
{
    if (m_filterEdit->text() == text) {
        return;
    }

    m_filterEdit->setText(text);
}

QString RepositorySidebar::filterText() const
{
    return m_filterEdit->text();
}

void RepositorySidebar::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }

    m_busy = busy;
    updateBusyState();
}

bool RepositorySidebar::isBusy() const
{
    return m_busy;
}

void RepositorySidebar::setEmptyText(const QString& text)
{
    const QString cleanText = text.trimmed();
    m_emptyText = cleanText.isEmpty() ? tr("No repositories") : cleanText;
    updateEmptyState();
}

QString RepositorySidebar::emptyText() const
{
    return m_emptyText;
}

void RepositorySidebar::handleFilterTextChanged(const QString& text)
{
    m_proxyModel->setFilterFixedString(text.trimmed());
    updateEmptyState();
    emit filterTextChanged(text);
}

void RepositorySidebar::handleRepositoryActivated(const QModelIndex& proxyIndex)
{
    const QModelIndex sourceIndex = mapToSourceIndex(proxyIndex);

    if (sourceIndex.isValid()) {
        emit repositoryActivated(sourceIndex);
    }
}

void RepositorySidebar::handleCurrentChanged(const QModelIndex& current,
                                             const QModelIndex& previous)
{
    Q_UNUSED(previous)

    const QModelIndex sourceIndex = mapToSourceIndex(current);

    if (sourceIndex.isValid()) {
        emit repositorySelectionChanged(sourceIndex);
    }
}

void RepositorySidebar::showContextMenu(const QPoint& position)
{
    m_contextProxyIndex = m_listView->indexAt(position);
    const bool hasRepository = m_contextProxyIndex.isValid();

    m_removeAction->setEnabled(hasRepository && !m_busy);
    m_favoriteAction->setEnabled(hasRepository && !m_busy);

    if (hasRepository) {
        const QModelIndex sourceIndex = contextSourceIndex();
        const bool favorite = sourceIndex.data(RepositoryListModel::FavoriteRole).toBool();
        m_favoriteAction->setText(favorite ? tr("Unfavorite") : tr("Favorite"));
    } else {
        m_favoriteAction->setText(tr("Favorite"));
    }

    m_contextMenu->exec(m_listView->viewport()->mapToGlobal(position));
}

void RepositorySidebar::handleRemoveAction()
{
    const QModelIndex sourceIndex = contextSourceIndex();

    if (sourceIndex.isValid()) {
        emit removeRepositoryRequested(sourceIndex);
    }
}

void RepositorySidebar::handleFavoriteAction()
{
    const QModelIndex sourceIndex = contextSourceIndex();

    if (!sourceIndex.isValid()) {
        return;
    }

    const bool favorite = sourceIndex.data(RepositoryListModel::FavoriteRole).toBool();
    emit favoriteRepositoryRequested(sourceIndex, !favorite);
}

void RepositorySidebar::updateEmptyState()
{
    const bool hasRows = m_proxyModel->rowCount() > 0;
    m_emptyLabel->setVisible(!hasRows);
    m_emptyLabel->setText(m_filterEdit->text().trimmed().isEmpty()
                              ? m_emptyText
                              : tr("No matching repositories"));
}

void RepositorySidebar::setupUi()
{
    setObjectName(QStringLiteral("RepositorySidebar"));
    setMinimumWidth(220);
    setMaximumWidth(380);

    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterRole(RepositoryListModel::DisplayNameRole);
    m_proxyModel->setDynamicSortFilter(true);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(8);

    auto* headerLayout = new QHBoxLayout;
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(6);

    m_titleLabel = new QLabel(tr("Repositories"), this);
    m_titleLabel->setObjectName(QStringLiteral("repositorySidebarTitle"));

    m_openButton = new QToolButton(this);
    m_openButton->setToolTip(tr("Open repository"));
    m_openButton->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));

    m_cloneButton = new QToolButton(this);
    m_cloneButton->setToolTip(tr("Clone repository"));
    m_cloneButton->setIcon(style()->standardIcon(QStyle::SP_DriveNetIcon));

    m_refreshButton = new QToolButton(this);
    m_refreshButton->setToolTip(tr("Refresh repositories"));
    m_refreshButton->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));

    headerLayout->addWidget(m_titleLabel, 1);
    headerLayout->addWidget(m_openButton);
    headerLayout->addWidget(m_cloneButton);
    headerLayout->addWidget(m_refreshButton);

    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setClearButtonEnabled(true);
    m_filterEdit->setPlaceholderText(tr("Filter repositories"));

    m_listView = new QListView(this);
    m_listView->setObjectName(QStringLiteral("repositorySidebarListView"));
    m_listView->setModel(m_proxyModel);
    m_listView->setAlternatingRowColors(true);
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_listView->setEditTriggers(QListView::NoEditTriggers);
    m_listView->setSelectionMode(QListView::SingleSelection);

    m_emptyLabel = new QLabel(m_emptyText, this);
    m_emptyLabel->setObjectName(QStringLiteral("repositorySidebarEmptyLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);

    rootLayout->addLayout(headerLayout);
    rootLayout->addWidget(m_filterEdit);
    rootLayout->addWidget(m_listView, 1);
    rootLayout->addWidget(m_emptyLabel);
}

void RepositorySidebar::setupActions()
{
    m_openAction = new QAction(tr("Open"), this);
    m_cloneAction = new QAction(tr("Clone"), this);
    m_refreshAction = new QAction(tr("Refresh"), this);
    m_removeAction = new QAction(tr("Remove"), this);
    m_favoriteAction = new QAction(tr("Favorite"), this);

    m_contextMenu = new QMenu(this);
    m_contextMenu->addAction(m_openAction);
    m_contextMenu->addAction(m_cloneAction);
    m_contextMenu->addAction(m_refreshAction);
    m_contextMenu->addSeparator();
    m_contextMenu->addAction(m_favoriteAction);
    m_contextMenu->addAction(m_removeAction);

    connect(m_openButton, &QToolButton::clicked,
            this, &RepositorySidebar::openRepositoryRequested);
    connect(m_cloneButton, &QToolButton::clicked,
            this, &RepositorySidebar::cloneRepositoryRequested);
    connect(m_refreshButton, &QToolButton::clicked,
            this, &RepositorySidebar::refreshRequested);

    connect(m_openAction, &QAction::triggered,
            this, &RepositorySidebar::openRepositoryRequested);
    connect(m_cloneAction, &QAction::triggered,
            this, &RepositorySidebar::cloneRepositoryRequested);
    connect(m_refreshAction, &QAction::triggered,
            this, &RepositorySidebar::refreshRequested);
    connect(m_removeAction, &QAction::triggered,
            this, &RepositorySidebar::handleRemoveAction);
    connect(m_favoriteAction, &QAction::triggered,
            this, &RepositorySidebar::handleFavoriteAction);

    connect(m_filterEdit, &QLineEdit::textChanged,
            this, &RepositorySidebar::handleFilterTextChanged);
    connect(m_listView, &QListView::activated,
            this, &RepositorySidebar::handleRepositoryActivated);
    connect(m_listView, &QListView::customContextMenuRequested,
            this, &RepositorySidebar::showContextMenu);
    connect(m_listView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &RepositorySidebar::handleCurrentChanged);

    connect(m_proxyModel, &QSortFilterProxyModel::rowsInserted,
            this, &RepositorySidebar::updateEmptyState);
    connect(m_proxyModel, &QSortFilterProxyModel::rowsRemoved,
            this, &RepositorySidebar::updateEmptyState);
    connect(m_proxyModel, &QSortFilterProxyModel::modelReset,
            this, &RepositorySidebar::updateEmptyState);
}

QModelIndex RepositorySidebar::mapToSourceIndex(const QModelIndex& proxyIndex) const
{
    if (!proxyIndex.isValid()) {
        return QModelIndex();
    }

    return m_proxyModel->mapToSource(proxyIndex);
}

QModelIndex RepositorySidebar::mapFromSourceIndex(const QModelIndex& sourceIndex) const
{
    if (!sourceIndex.isValid()) {
        return QModelIndex();
    }

    return m_proxyModel->mapFromSource(sourceIndex);
}

QModelIndex RepositorySidebar::contextSourceIndex() const
{
    return mapToSourceIndex(m_contextProxyIndex);
}

void RepositorySidebar::updateBusyState()
{
    m_openButton->setEnabled(!m_busy);
    m_cloneButton->setEnabled(!m_busy);
    m_refreshButton->setEnabled(!m_busy);
    m_filterEdit->setEnabled(!m_busy);

    m_openAction->setEnabled(!m_busy);
    m_cloneAction->setEnabled(!m_busy);
    m_refreshAction->setEnabled(!m_busy);
    m_removeAction->setEnabled(!m_busy);
    m_favoriteAction->setEnabled(!m_busy);
}
