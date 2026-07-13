#include "AuthController.h"

#include "services/AuthService.h"

AuthController::AuthController(AuthService* authService,
                               QObject* parent)
    : BaseController(parent),
    m_authService(authService)
{
}

Result<Account> AuthController::login(const QString& token)
{
    qDebug() << "[AuthController] Login requested...";

    if (!m_authService) {
        const QString errorMessage = QStringLiteral("AuthService is not available.");
        emit loginFailed(errorMessage);
        return Result<Account>::failure(errorMessage);
    }

    const Result<Account> result = m_authService->login(token);

    if (result.isFailure()) {
        qDebug() << "[AuthController] Login failed:" << result.errorMessage();
        emit loginFailed(result.errorMessage());
        emit errorOccurred(QStringLiteral("login"), result.errorMessage());
        return result;
    }

    m_currentAccount = result.value();
    qDebug() << "[AuthController] Login complete — account:" << m_currentAccount.login();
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
    qDebug() << "[AuthController] Restoring saved login...";

    if (!m_authService) {
        return Result<Account>::failure(QStringLiteral("AuthService is not available."));
    }

    const Result<Account> result = m_authService->restoreLogin();

    if (result.isSuccess()) {
        m_currentAccount = result.value();
        qDebug() << "[AuthController] Restored login — user:" << m_currentAccount.login();
        emit loginSucceeded(m_currentAccount);
    } else {
        qDebug() << "[AuthController] No saved login:" << result.errorMessage();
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
