#include "commitpanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

CommitPanel::CommitPanel(QWidget* parent)
    : QWidget(parent),
    m_commitMessageEdit(nullptr),
    m_commitButton(nullptr)
{
    setObjectName(QStringLiteral("commitPanel"));
    setMinimumHeight(130);
    setMaximumHeight(200);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    // 标题行：label + 提交按钮
    auto* headerLayout = new QHBoxLayout;
    headerLayout->setContentsMargins(0, 0, 0, 0);

    auto* titleLabel = new QLabel(tr("Commit Message"), this);
    titleLabel->setObjectName(QStringLiteral("commitPanelTitle"));

    m_commitButton = new QPushButton(
        style()->standardIcon(QStyle::SP_DialogApplyButton),
        tr("Commit"), this);
    m_commitButton->setObjectName(QStringLiteral("commitButton"));
    m_commitButton->setEnabled(false);

    headerLayout->addWidget(titleLabel, 1);
    headerLayout->addWidget(m_commitButton);

    // 消息输入框
    m_commitMessageEdit = new QPlainTextEdit(this);
    m_commitMessageEdit->setObjectName(QStringLiteral("commitMessageEdit"));
    m_commitMessageEdit->setPlaceholderText(tr("Enter commit message..."));
    m_commitMessageEdit->setMaximumBlockCount(200);

    layout->addLayout(headerLayout);
    layout->addWidget(m_commitMessageEdit, 1);

    connect(m_commitButton, &QPushButton::clicked,
            this, &CommitPanel::handleCommitClicked);
    connect(m_commitMessageEdit, &QPlainTextEdit::textChanged,
            this, &CommitPanel::handleTextChanged);
}

void CommitPanel::setMessage(const QString& message)
{
    m_commitMessageEdit->setPlainText(message);
}

QString CommitPanel::message() const
{
    return m_commitMessageEdit->toPlainText();
}

void CommitPanel::clear()
{
    m_commitMessageEdit->clear();
    m_commitButton->setEnabled(false);
}

void CommitPanel::setCommitEnabled(bool enabled)
{
    m_commitButton->setEnabled(enabled);
}

void CommitPanel::setReadOnly(bool readOnly)
{
    m_commitMessageEdit->setReadOnly(readOnly);
    m_commitButton->setVisible(!readOnly);
}

void CommitPanel::handleCommitClicked()
{
    const QString msg = message().trimmed();

    if (msg.isEmpty()) {
        return;
    }

    emit commitRequested(msg);
}

void CommitPanel::handleTextChanged()
{
    const QString& text = m_commitMessageEdit->toPlainText();
    m_commitButton->setEnabled(!text.trimmed().isEmpty());
    emit messageChanged(text);
}
