cmake\_minimum\_required(VERSION 3.19)

project(RepoMind LANGUAGES CXX)



find\_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)



qt\_standard\_project\_setup()



qt\_add\_executable(RepoMind

&#x20;   WIN32 MACOSX\_BUNDLE

&#x20;   src/main.cpp

&#x20;   src/mainwindow.cpp

&#x20;   src/mainwindow.h

&#x20;   src/mainwindow.ui

&#x20;   src/domain/repository.h src/domain/repository.cpp

&#x20;   src/domain/commit.h src/domain/commit.cpp

&#x20;   src/domain/branch.h src/domain/branch.cpp

&#x20;   src/domain/filechange.h src/domain/filechange.cpp

&#x20;   src/domain/diff.h src/domain/diff.cpp

&#x20;   src/infrastructure/result.h

&#x20;   src/infrastructure/gitcommandexecutor.h src/infrastructure/gitcommandexecutor.cpp

&#x20;   src/infrastructure/logger.h src/infrastructure/logger.cpp

&#x20;   src/services/settingsservice.h src/services/settingsservice.cpp

&#x20;   src/services/gitservice.h src/services/gitservice.cpp

&#x20;   src/services/gittaskrunner.h src/services/gittaskrunner.cpp







)



target\_include\_directories(RepoMind PRIVATE

&#x20;   ${CMAKE\_CURRENT\_SOURCE\_DIR}/src

)



target\_link\_libraries(RepoMind

&#x20;   PRIVATE

&#x20;       Qt::Core

&#x20;       Qt::Widgets

)



include(GNUInstallDirs)



install(TARGETS RepoMind

&#x20;   BUNDLE  DESTINATION .

&#x20;   RUNTIME DESTINATION ${CMAKE\_INSTALL\_BINDIR}

&#x20;   LIBRARY DESTINATION ${CMAKE\_INSTALL\_LIBDIR}

)



qt\_generate\_deploy\_app\_script(

&#x20;   TARGET RepoMind

&#x20;   OUTPUT\_SCRIPT deploy\_script

&#x20;   NO\_UNSUPPORTED\_PLATFORM\_ERROR

)

install(SCRIPT ${deploy\_script})



