#include "application.h"

#include "appcontext.h"
#include "infrastructure/logger.h"
#include "services/settingsservice.h"
#include "ui/mainwindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>

namespace {
const char* OrganizationName = "RepoMind";
const char* ApplicationName = "RepoMind";
const char* ApplicationVersion = "0.1.0";

QString defaultLogFilePath()
{
    QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);

    if (basePath.trimmed().isEmpty()) {
        basePath = QDir::homePath() + QStringLiteral("/.repomind");
    }

    return QDir(basePath).filePath(QStringLiteral("logs/repomind.log"));
}
}

Application::Application(QApplication& qtApplication)
    : m_qtApplication(qtApplication),
    m_initialized(false),
    m_loggerInstalled(false)
{
}

Application::~Application()
{
    shutdown();
}

Result<void> Application::initialize()
{
    if (m_initialized) {
        return Result<void>::success();
    }

    configureApplicationMetadata();
    initializeLogger();
    initializeAppContext();
    initializeMainWindow();
    connectApplicationSignals();

    m_initialized = true;
    m_lastError.clear();

    Logger::instance().info(QStringLiteral("Application initialized"), QStringLiteral("Application"));
    return Result<void>::success();
}

Result<void> Application::showMainWindow()
{
    const Result<void> initializeResult = initialize();

    if (initializeResult.isFailure()) {
        setLastError(initializeResult.errorMessage());
        return initializeResult;
    }

    if (!m_mainWindow) {
        const QString errorMessage = QStringLiteral("Main window is not available.");
        setLastError(errorMessage);
        return Result<void>::failure(errorMessage);
    }

    m_mainWindow->show();
    m_mainWindow->raise();
    m_mainWindow->activateWindow();

    return Result<void>::success();
}

int Application::run()
{
    const Result<void> showResult = showMainWindow();

    if (showResult.isFailure()) {
        Logger::instance().error(showResult.errorMessage(), QStringLiteral("Application"));
        return 1;
    }

    return m_qtApplication.exec();
}

void Application::shutdown()
{
    if (!m_initialized && !m_loggerInstalled) {
        return;
    }

    saveMainWindowState();

    if (m_aboutToQuitConnection) {
        QObject::disconnect(m_aboutToQuitConnection);
        m_aboutToQuitConnection = QMetaObject::Connection();
    }

    // 先销毁主窗口（UI 层），再销毁 AppContext（Service / Model 层）
    m_mainWindow.reset();

    if (m_appContext) {
        m_appContext->shutdown();
        m_appContext.reset();
    }

    if (m_loggerInstalled) {
        Logger::uninstallQtMessageHandler();
        m_loggerInstalled = false;
    }

    m_initialized = false;
}

bool Application::isInitialized() const
{
    return m_initialized;
}

QApplication& Application::qtApplication() const
{
    return m_qtApplication;
}

SettingsService* Application::settingsService() const
{
    return m_appContext ? m_appContext->settingsService() : nullptr;
}

GitService* Application::gitService() const
{
    return m_appContext ? m_appContext->gitService() : nullptr;
}

GitTaskRunner* Application::gitTaskRunner() const
{
    return m_appContext ? m_appContext->gitTaskRunner() : nullptr;
}

MainWindow* Application::mainWindow() const
{
    return m_mainWindow.get();
}

AppContext* Application::appContext() const
{
    return m_appContext.get();
}

QString Application::lastError() const
{
    return m_lastError;
}

void Application::updateGitExecutablePath(const QString& gitExecutablePath)
{
    if (m_appContext) {
        m_appContext->updateGitExecutablePath(gitExecutablePath.trimmed());
    }
}

void Application::configureApplicationMetadata()
{
    QCoreApplication::setOrganizationName(QString::fromLatin1(OrganizationName));
    QCoreApplication::setApplicationName(QString::fromLatin1(ApplicationName));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(ApplicationVersion));
}

void Application::initializeLogger()
{
    Logger& logger = Logger::instance();
    logger.setConsoleEnabled(true);
    logger.setLogFilePath(defaultLogFilePath());
    logger.setFileEnabled(true);
    logger.setMinimumLevel(Logger::Level::Debug);

    if (!m_loggerInstalled) {
        Logger::installQtMessageHandler();
        m_loggerInstalled = true;
    }
}

void Application::initializeAppContext()
{
    m_appContext = std::make_unique<AppContext>();
    m_appContext->initialize();

    Logger::instance().info(QStringLiteral("AppContext initialized"), QStringLiteral("Application"));
}

void Application::initializeMainWindow()
{
    m_mainWindow = std::make_unique<MainWindow>();

    if (m_appContext) {
        m_appContext->setMainWindow(m_mainWindow.get());
    }

    restoreMainWindowState();
}

void Application::restoreMainWindowState()
{
    if (!m_appContext || !m_mainWindow) {
        return;
    }

    SettingsService* settings = m_appContext->settingsService();
    if (!settings) {
        return;
    }

    const QByteArray geometry = settings->mainWindowGeometry();
    if (!geometry.isEmpty()) {
        m_mainWindow->restoreGeometry(geometry);
    }

    const QByteArray state = settings->mainWindowState();
    if (!state.isEmpty()) {
        m_mainWindow->restoreState(state);
    }
}

void Application::saveMainWindowState()
{
    if (!m_appContext || !m_mainWindow) {
        return;
    }

    SettingsService* settings = m_appContext->settingsService();
    if (!settings) {
        return;
    }

    settings->setMainWindowGeometry(m_mainWindow->saveGeometry());
    settings->setMainWindowState(m_mainWindow->saveState());
}

void Application::connectApplicationSignals()
{
    if (m_aboutToQuitConnection) {
        return;
    }

    m_aboutToQuitConnection = QObject::connect(&m_qtApplication,
                                               &QCoreApplication::aboutToQuit,
                                               &m_qtApplication,
                                               [this]() {
                                                   saveMainWindowState();
                                               });
}

void Application::setLastError(const QString& errorMessage)
{
    m_lastError = errorMessage.trimmed();
}
