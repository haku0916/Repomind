#include "preferencesdialog.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

PreferencesDialog::PreferencesDialog(QWidget* parent)
    : QDialog(parent),
    m_defaultRepoPathEdit(nullptr),
    m_userNameEdit(nullptr),
    m_userEmailEdit(nullptr)
{
    setObjectName(QStringLiteral("preferencesDialog"));
    setWindowTitle(tr("Preferences"));
    resize(480, 240);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(12);

    auto* formLayout = new QFormLayout;
    formLayout->setSpacing(8);

    // 默认仓库路径
    auto* pathLayout = new QHBoxLayout;
    m_defaultRepoPathEdit = new QLineEdit(this);
    m_defaultRepoPathEdit->setPlaceholderText(tr("Default directory for repositories"));
    pathLayout->addWidget(m_defaultRepoPathEdit, 1);

    auto* browseButton = new QPushButton(tr("Browse..."), this);
    browseButton->setFixedWidth(100);
    pathLayout->addWidget(browseButton);

    formLayout->addRow(tr("Default Repository Path:"), pathLayout);

    // Git 用户名
    m_userNameEdit = new QLineEdit(this);
    m_userNameEdit->setPlaceholderText(tr("Your Git user name"));
    formLayout->addRow(tr("Git User Name:"), m_userNameEdit);

    // Git 邮箱
    m_userEmailEdit = new QLineEdit(this);
    m_userEmailEdit->setPlaceholderText(tr("Your Git email address"));
    formLayout->addRow(tr("Git Email:"), m_userEmailEdit);

    layout->addLayout(formLayout);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttonBox);

    connect(browseButton, &QPushButton::clicked, this, &PreferencesDialog::handleBrowse);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &PreferencesDialog::handleAccept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void PreferencesDialog::setDefaultRepositoryPath(const QString& path)
{
    m_defaultRepoPathEdit->setText(path.trimmed());
}

void PreferencesDialog::setGitUserName(const QString& name)
{
    m_userNameEdit->setText(name.trimmed());
}

void PreferencesDialog::setGitUserEmail(const QString& email)
{
    m_userEmailEdit->setText(email.trimmed());
}

QString PreferencesDialog::defaultRepositoryPath() const
{
    return m_defaultRepoPathEdit->text().trimmed();
}

QString PreferencesDialog::gitUserName() const
{
    return m_userNameEdit->text().trimmed();
}

QString PreferencesDialog::gitUserEmail() const
{
    return m_userEmailEdit->text().trimmed();
}

void PreferencesDialog::handleBrowse()
{
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("Select Default Repository Path"),
        m_defaultRepoPathEdit->text());

    if (!dir.isEmpty()) {
        m_defaultRepoPathEdit->setText(dir);
    }
}

void PreferencesDialog::handleAccept()
{
    emit settingsChanged();
    accept();
}
