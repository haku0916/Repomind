cmake_minimum_required(VERSION 3.19)
project(SakiGit LANGUAGES CXX RC)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Concurrent Network Svg)

qt_standard_project_setup()

set(CMAKE_AUTORCC ON)

qt_add_executable(SakiGit
    MACOSX_BUNDLE
    main.cpp
    theme/ThemeManager.h theme/ThemeManager.cpp
    ui/mainwindow.cpp
    ui/mainwindow.h
    ui/mainwindow.ui
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/repomind.qrc
    domain/gittypes.h domain/gittypes.cpp
    domain/Stash.h domain/Stash.cpp
    domain/Remote.h domain/Remote.cpp
    domain/CommitMessageSuggestion.h domain/CommitMessageSuggestion.cpp
    ui/branchespage.h ui/branchespage.cpp
    ui/changespage.h ui/changespage.cpp
    ui/clonedialog.h ui/clonedialog.cpp
    ui/commitpanel.h ui/commitpanel.cpp
    ui/diffviewer.h ui/diffviewer.cpp
    ui/historypage.h ui/historypage.cpp
    ui/preferencesdialog.h ui/preferencesdialog.cpp
    ui/toastmanager.h ui/toastmanager.cpp
    ui/StashPage.h ui/StashPage.cpp
    ui/RemoteSettingsPage.h ui/RemoteSettingsPage.cpp
    ui/TerminalWidget.h ui/TerminalWidget.cpp
    ui/MergeDialog.h ui/MergeDialog.cpp
    ui/RebaseDialog.h ui/RebaseDialog.cpp
    ui/ConflictResolver.h ui/ConflictResolver.cpp
    ui/ConflictPage.h ui/ConflictPage.cpp
    ui/ConflictResolver.h ui/ConflictResolver.cpp
    ui/MergeDialog.h ui/MergeDialog.cpp
    ui/MergeEditor.h ui/MergeEditor.cpp
    ui/RebaseDialog.h ui/RebaseDialog.cpp
    ui/ThreeWayMergeViewer.h ui/ThreeWayMergeViewer.cpp
    ui/PageHeaderWidget.h ui/PageHeaderWidget.cpp
    ui/uiutils.h
    domain/repository.h domain/repository.cpp
    domain/commit.h domain/commit.cpp
    domain/branch.h domain/branch.cpp
    domain/filechange.h domain/filechange.cpp
    domain/diff.h domain/diff.cpp
    domain/Stash.h domain/Stash.cpp
    domain/ConflictFile.h domain/ConflictFile.cpp
    domain/GitOperationResult.h domain/GitOperationResult.cpp
    domain/MergeFileContent.h domain/MergeFileContent.cpp
    domain/DomainUtils.h
    domain/Operators.h
    domain/CommandLogEntry.h
    infrastructure/result.h
    infrastructure/AIClient.h infrastructure/AIClient.cpp
    infrastructure/gitcommandexecutor.h infrastructure/gitcommandexecutor.cpp
    infrastructure/logger.h infrastructure/logger.cpp
    infrastructure/PathUtils.h
    infrastructure/ResultUtils.h
    services/settingsservice.h services/settingsservice.cpp
    services/AIService.h services/AIService.cpp
    services/TerminalService.h services/TerminalService.cpp
    services/CommitMessageService.h services/CommitMessageService.cpp
    services/gitservice.h services/gitservice.cpp
    services/gittaskrunner.h services/gittaskrunner.cpp
    services/syncservice.h services/syncservice.cpp
    services/branchservice.h services/branchservice.cpp
    services/StashService.h services/StashService.cpp
    services/RemoteService.h services/RemoteService.cpp
    services/repositoryservice.h services/repositoryservice.cpp
    services/StashService.h services/StashService.cpp
    services/MergeService.h services/MergeService.cpp
    services/RebaseService.h services/RebaseService.cpp
    services/ConflictService.h services/ConflictService.cpp
    services/MergeToolService.h services/MergeToolService.cpp
    services/BaseService.h
    models/repositorylistmodel.h models/repositorylistmodel.cpp
    models/filechangemodel.h models/filechangemodel.cpp
    models/commithistorymodel.h models/commithistorymodel.cpp
    models/CommitMessageSuggestionModel.h models/CommitMessageSuggestionModel.cpp
    models/difflinemodel.h models/difflinemodel.cpp
    models/branchlistmodel.h models/branchlistmodel.cpp
    models/StashListModel.h models/StashListModel.cpp
    models/RemoteListModel.h models/RemoteListModel.cpp
    models/ConflictFileModel.h models/ConflictFileModel.cpp
    models/TerminalOutputModel.h models/TerminalOutputModel.cpp
    models/MergeLineModel.h models/MergeLineModel.cpp
    models/BaseTableModel.h
    models/BaseKeyedTableModel.h
    models/BaseListModel.h
    app/application.h app/application.cpp
    app/appcontext.h app/appcontext.cpp
    ui/repositorysidebar.h ui/repositorysidebar.cpp
    ui/PageHeaderWidget.h
    ui/PageHeaderWidget.cpp
    ui/uiutils.h
    infrastructure/error.h infrastructure/error.cpp
    infrastructure/result.cpp
    infrastructure/ResultUtils.h
    infrastructure/PathUtils.h
    controllers/AICommitController.h controllers/AICommitController.cpp
    controllers/maincontroller.h controllers/maincontroller.cpp
    controllers/repositorycontroller.h controllers/repositorycontroller.cpp
    controllers/changescontroller.h controllers/changescontroller.cpp
    controllers/historycontroller.h controllers/historycontroller.cpp
    controllers/branchcontroller.h controllers/branchcontroller.cpp
    controllers/StashController.h controllers/StashController.cpp
    controllers/RemoteController.h controllers/RemoteController.cpp
    controllers/TerminalController.h controllers/TerminalController.cpp
    controllers/synccontroller.h controllers/synccontroller.cpp
    controllers/StashController.h controllers/StashController.cpp
    controllers/MergeController.h controllers/MergeController.cpp
    controllers/RebaseController.h controllers/RebaseController.cpp
    controllers/ConflictController.h controllers/ConflictController.cpp
    controllers/MergeToolController.h controllers/MergeToolController.cpp
    controllers/BaseController.h
    controllers/GitOperationController.h
    test/gitcommandexecutortest.h test/gitcommandexecutortest.cpp
    test/diffparsetest.h test/diffparsetest.cpp
    test/BranchServiceTest.h test/BranchServiceTest.cpp
    test/RepositoryServiceTest.h test/RepositoryServiceTest.cpp
    test/SettingServiceTest.h test/SettingServiceTest.cpp
    test/SyncServiceTest.h test/SyncServiceTest.cpp
    test/FileChangeModelTest.h test/FileChangeModelTest.cpp
    test/CommitHistoryModelTest.h test/CommitHistoryModelTest.cpp
    test/BranchListModelTest.h test/BranchListModelTest.cpp
    test/AIServiceTest.h test/AIServiceTest.cpp
    test/CommitMessageServiceTest.h test/CommitMessageServiceTest.cpp
    test/StashServiceTest.h test/StashServiceTest.cpp
    test/StashListModelTest.h test/StashListModelTest.cpp
    test/RemoteServiceTest.h test/RemoteServiceTest.cpp
    test/MergeServiceTest.h test/MergeServiceTest.cpp
    test/RebaseServiceTest.h test/RebaseServiceTest.cpp
    test/TestUtils.h
    domain/Account.h
    domain/Account.cpp
    domain/PullRequest.h
    domain/PullRequest.cpp
    infrastructure/HttpClient.h
    infrastructure/HttpClient.cpp
    services/AuthService.h
    services/AuthService.cpp
    services/CredentialStore.h
    services/CredentialStore.cpp
    services/GitHubApiClient.h
    services/GitHubApiClient.cpp
    services/PullRequestService.h
    services/PullRequestService.cpp
    controllers/AuthController.h
    controllers/AuthController.cpp
    controllers/PullRequestController.h
    controllers/PullRequestController.cpp
    models/PullRequestModel.h
    models/PullRequestModel.cpp
    ui/LoginDialog.h
    ui/LoginDialog.cpp
    ui/PullRequestsPage.h
    ui/PullRequestsPage.cpp
    test/AuthServiceTest.cpp
    test/AuthServiceTest.h
    test/CredentialStoreTest.cpp
    test/CredentialStoreTest.h
    test/PullRequestModelTest.cpp
    test/PullRequestModelTest.h
    test/PullRequestServiceTest.cpp
    test/PullRequestServiceTest.h
    domain/ReviewFinding.h
    domain/ReviewFinding.cpp
    services/CodeReviewService.h
    services/CodeReviewService.cpp
    controllers/CodeReviewController.h
    controllers/CodeReviewController.cpp
    models/ReviewFindingModel.h
    models/ReviewFindingModel.cpp
    ui/ReviewPanel.h
    ui/ReviewPanel.cpp
    test/CodeReviewServiceTest.cpp
    test/ReviewFindingModelTest.cpp
    domain/Tag.h
    models/CommitGraphModel.cpp models/CommitGraphModel.h
    domain/CodeHostingPlatform.h
    infrastructure/ICodeHostingProvider.h
    services/ProviderFactory.cpp
    services/ProviderFactory.h
    services/providers/GitHubProvider.cpp
    services/providers/GitHubProvider.h
    services/providers/GitLabProvider.cpp
    services/providers/GitLabProvider.h
    services/providers/GiteeProvider.cpp
    services/providers/GiteeProvider.h
    ui/CommitGraphView.h ui/CommitGraphView.cpp
    cli/CliMain.cpp
    cli/CliApplication.h cli/CliApplication.cpp
    cli/CliCommand.h
    cli/CliCommandParser.h cli/CliCommandParser.cpp
    cli/CliResult.h
    cli/GenerateCommitCommand.h cli/GenerateCommitCommand.cpp
    cli/ReviewCommand.h cli/ReviewCommand.cpp
    test/CliCommandParserTest.h test/CliCommandParserTest.cpp
    test/GenerateCommitCommandTest.h test/GenerateCommitCommandTest.cpp
    test/ReviewCommandTest.h test/ReviewCommandTest.cpp
    app.rc
)

target_include_directories(SakiGit PRIVATE
	    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(SakiGit
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::Concurrent
        Qt6::Network
        Qt6::Svg
)

include(GNUInstallDirs)

install(TARGETS SakiGit
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET SakiGit
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
