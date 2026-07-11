#include "AuthController.h"

#include "services/AuthService.h"

AuthController::AuthController(AuthService* authService,
                               QObject* parent)
    : QObject(parent),
    m_authService(authService)
{
}

Result<Account> AuthController::login(const QString& token)
{
    if (!m_authService) {
        const QString errorMessage = QStringLiteral("AuthService is not available.");
        emit loginFailed(errorMessage);
        return Result<Account>::failure(errorMessage);
    }

    const Result<Account> result = m_authService->login(token);

    if (result.isFailure()) {
        emit loginFailed(result.errorMessage());
        emit errorOccurred(QStringLiteral("login"), result.errorMessage());
        return result;
    }

    m_currentAccount = result.value();
    emit loginSucceeded(m_currentAccount);
    return result;
}

Result<void> AuthController::logout()
{
    if (!m_authService) {
        const QString errorMessage = QStringLiteral("AuthService is not available.");
        emit errorOccurred(QStringLiteral("logout"), errorMessage);
        return Result<void>::failure(errorMessage);
    }

    const Result<void> result = m_authService->logout();

    if (result.isFailure()) {
        emit errorOccurred(QStringLiteral("logout"), result.errorMessage());
        return result;
    }

    m_currentAccount = Account();
    emit logoutCompleted();
    return Result<void>::success();
}

Result<Account> AuthController::restoreLogin()
{
    if (!m_authService) {
        return Result<Account>::failure(QStringLiteral("AuthService is not available."));
    }

    const Result<Account> result = m_authService->restoreLogin();

    if (result.isSuccess()) {
        m_currentAccount = result.value();
        emit loginSucceeded(m_currentAccount);
    }

    return result;
}

bool AuthController::isLoggedIn() const
{
    return m_currentAccount.isLoggedIn();
}

Account AuthController::currentAccount() const
{
    return m_currentAccount;
}
