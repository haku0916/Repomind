#include "diffviewer.h"

#include <QAbstractItemModel>
#include <QHeaderView>
#include <QLabel>
#include <QStackedLayout>
#include <QTableView>
#include <QVBoxLayout>

DiffViewer::DiffViewer(QWidget* parent)
    : QWidget(parent),
    m_placeholderLabel(nullptr),
    m_tableView(nullptr)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_tableView = new QTableView(this);
    m_tableView->setObjectName(QStringLiteral("diffViewerTable"));
    m_tableView->setAlternatingRowColors(false);
    m_tableView->setShowGrid(false);
    m_tableView->setEditTriggers(QTableView::NoEditTriggers);
    m_tableView->setSelectionBehavior(QTableView::SelectRows);
    m_tableView->setSelectionMode(QTableView::SingleSelection);
    m_tableView->setWordWrap(false);
    m_tableView->verticalHeader()->setVisible(false);
    m_tableView->verticalHeader()->setDefaultSectionSize(20);
    m_tableView->horizontalHeader()->setStretchLastSection(true);

    m_placeholderLabel = new QLabel(this);
    m_placeholderLabel->setObjectName(QStringLiteral("diffViewerPlaceholder"));
    m_placeholderLabel->setAlignment(Qt::AlignCenter);
    m_placeholderLabel->setText(tr("Select a changed file to view diff"));
    m_placeholderLabel->hide();

    layout->addWidget(m_tableView);
    layout->addWidget(m_placeholderLabel);
}

void DiffViewer::setModel(QAbstractItemModel* model)
{
    m_tableView->setModel(model);

    if (model && model->rowCount() > 0) {
        m_placeholderLabel->hide();
        m_tableView->show();

        // 自动适配列宽：行号列固定，内容列拉伸
        QHeaderView* header = m_tableView->horizontalHeader();
        if (header->count() > 0) {
            header->resizeSection(0, 60);  // OldLineNumber
        }
        if (header->count() > 1) {
            header->resizeSection(1, 60);  // NewLineNumber
        }
    } else {
        m_tableView->hide();
        m_placeholderLabel->show();
    }
}

QAbstractItemModel* DiffViewer::model() const
{
    return m_tableView->model();
}

QTableView* DiffViewer::tableView() const
{
    return m_tableView;
}

void DiffViewer::clear()
{
    m_tableView->setModel(nullptr);
    m_placeholderLabel->show();
}

void DiffViewer::setPlaceholderText(const QString& text)
{
    const QString clean = text.trimmed();
    m_placeholderLabel->setText(clean.isEmpty()
        ? tr("Select a changed file to view diff") : clean);
}
