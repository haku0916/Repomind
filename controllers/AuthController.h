#ifndef AUTHCONTROLLER_H
#define AUTHCONTROLLER_H

#include "BaseController.h"
#include "domain/Account.h"
#include "infrastructure/result.h"

#include <QString>

class AuthService;

class AuthController : public BaseController
{
    Q_OBJECT

public:
    explicit AuthController(AuthService* authService,
                            QObject* parent = nullptr);

    Result<Account> login(const QString& token);
    Result<void> logout();
    Result<Account> restoreLogin();
    bool isLoggedIn() const;
    Account currentAccount() const;

signals:
    void loginSucceeded(const Account& account);
    void loginFailed(const QString& errorMessage);
    void logoutCompleted();

private:
    AuthService* m_authService;
    Account m_currentAccount;
};

#endif // AUTHCONTROLLER_H
