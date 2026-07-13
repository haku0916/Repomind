#include "LoginDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget* parent)
    : QDialog(parent),
    m_tokenEdit(nullptr),
    m_statusLabel(nullptr),
    m_loginButton(nullptr)
{
    setupUi();
}

QString LoginDialog::token() const
{
    return m_tokenEdit->text().trimmed();
}

void LoginDialog::setupUi()
{
    setObjectName(QStringLiteral("loginDialog"));
    setWindowTitle(tr("GitHub Login"));
    setMinimumWidth(440);
    resize(480, 220);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(12);

    auto* infoLabel = new QLabel(tr(
        "Enter your GitHub Personal Access Token to log in.\n"
        "Create one at GitHub → Settings → Developer settings → Personal access tokens.\n"
        "Required scopes: repo, read:user."), this);
    infoLabel->setWordWrap(true);

    auto* formLayout = new QFormLayout;
    m_tokenEdit = new QLineEdit(this);
    m_tokenEdit->setEchoMode(QLineEdit::Password);
    m_tokenEdit->setPlaceholderText(tr("ghp_xxxxxxxxxxxxxxxxxxxx"));
    formLayout->addRow(tr("Token:"), m_tokenEdit);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setVisible(false);

    auto* buttonBox = new QDialogButtonBox(this);
    m_loginButton = buttonBox->addButton(tr("Login"), QDialogButtonBox::AcceptRole);
    buttonBox->addButton(QDialogButtonBox::Cancel);

    layout->addWidget(infoLabel);
    layout->addLayout(formLayout);
    layout->addWidget(m_statusLabel);
    layout->addWidget(buttonBox);

    connect(m_loginButton, &QPushButton::clicked, this, &LoginDialog::handleLoginClicked);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void LoginDialog::handleLoginClicked()
{
    const QString t = token();
    if (t.isEmpty()) {
        m_statusLabel->setText(tr("Please enter a token."));
        m_statusLabel->setStyleSheet(QStringLiteral("color: red;"));
        m_statusLabel->setVisible(true);
        return;
    }

    emit loginRequested(t);
}
