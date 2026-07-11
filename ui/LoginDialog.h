#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget* parent = nullptr);

    QString token() const;

signals:
    void loginRequested(const QString& token);

private slots:
    void handleLoginClicked();

private:
    void setupUi();

    QLineEdit* m_tokenEdit;
    QLabel* m_statusLabel;
    QPushButton* m_loginButton;
};

#endif // LOGINDIALOG_H
