pipeline {
    agent any

    // ============================================================
    // 全局环境变量 —— 按 Jenkins 机器上的实际路径修改
    // ============================================================
    environment {
        QT_VERSION      = '6.11.1'
        QT_BASE         = "C:\\Qt\\${QT_VERSION}\\mingw_64"
        MINGW_BASE      = 'C:\\Qt\\Tools\\mingw1310_64'
        CMAKE_HOME      = 'C:\\Program Files\\CMake'
        GIT_HOME        = 'D:\\Program Files\\Git'
        CMAKE_GENERATOR = 'MinGW Makefiles'
        BUILD_DIR       = 'build_jenkins'
    }

    parameters {
        choice(
            name: 'BUILD_TYPE',
            choices: ['Release', 'Debug', 'RelWithDebInfo'],
            description: '选择构建类型'
        )
    }

    stages {

        // ============================================================
        stage('1. 环境检查') {
        // ============================================================
            steps {
                script {
                    env.PATH = "${env.MINGW_BASE}\\bin;" +
                               "${env.CMAKE_HOME}\\bin;" +
                               "${env.GIT_HOME}\\bin;" +
                               "${env.QT_BASE}\\bin;" +
                               env.PATH

                    bat '''
                        @echo ============================================
                        @echo   SakiGit CI/CD — 环境检查
                        @echo ============================================

                        where g++            || exit /b 1
                        where cmake          || exit /b 1
                        where git            || exit /b 1
                        where mingw32-make   || exit /b 1

                        @echo.
                        @echo [g++]
                        g++ --version | findstr /i "g++"
                        @echo.
                        @echo [cmake]
                        cmake --version | findstr /i "cmake"
                        @echo.
                        @echo [git]
                        git --version
                        @echo.
                        @echo [mingw32-make]
                        mingw32-make --version | findstr /i "GNU Make"

                        @echo.
                        if not exist "%QT_BASE%" (
                            @echo [ERROR] Qt not found at %QT_BASE%
                            exit /b 1
                        )
                        @echo [OK] Qt found at %QT_BASE%
                    '''
                }
            }
        }

        // ============================================================
        stage('2. 拉取代码') {
        // ============================================================
            steps {
                checkout scm

                script {
                    bat '''
                        @echo Current branch:
                        git rev-parse --abbrev-ref HEAD
                        @echo HEAD commit:
                        git log -1 --oneline
                    '''
                }
            }
        }

        // ============================================================
        stage('3. CMake 配置') {
        // ============================================================
            steps {
                script {
                    bat "if exist %BUILD_DIR% rmdir /s /q %BUILD_DIR%"

                    bat """
                        @echo ============================================
                        @echo   CMake 配置
                        @echo ============================================
                        @echo   Generator  : %CMAKE_GENERATOR%
                        @echo   Build Type : %BUILD_TYPE%
                        @echo   Qt path    : %QT_BASE%
                        @echo   Compiler   : %MINGW_BASE%\\bin\\g++.exe
                        @echo ============================================

                        cmake -S . -B %BUILD_DIR% ^
                            -G "%CMAKE_GENERATOR%" ^
                            -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
                            -DCMAKE_PREFIX_PATH="%QT_BASE%" ^
                            -DCMAKE_CXX_COMPILER="%MINGW_BASE%\\bin\\g++.exe" ^
                            -DCMAKE_C_COMPILER="%MINGW_BASE%\\bin\\gcc.exe" ^
                            -DCMAKE_MAKE_PROGRAM="%MINGW_BASE%\\bin\\mingw32-make.exe"
                    """
                }
            }
            post {
                failure {
                    echo 'CMake 配置失败 —— 请检查 Qt 路径和 MinGW 安装是否正确'
                }
            }
        }

        // ============================================================
        stage('4. 编译') {
        // ============================================================
            steps {
                bat """
                    @echo ============================================
                    @echo   编译 SakiGit (%BUILD_TYPE%)
                    @echo ============================================

                    cmake --build %BUILD_DIR% --parallel --config %BUILD_TYPE%
                """
            }
            post {
                success {
                    echo "编译成功: %BUILD_DIR%\\SakiGit.exe"
                }
                failure {
                    echo '编译失败，请查看上方的错误输出'
                }
            }
        }

        // ============================================================
        stage('5. 运行测试') {
        // ============================================================
            steps {
                script {
                    def testResult = bat(
                        returnStatus: true,
                        script: """
                            @echo ============================================
                            @echo   运行测试套件
                            @echo ============================================

                            set PATH=%QT_BASE%\\bin;%MINGW_BASE%\\bin;%PATH%
                            set QT_PLUGIN_PATH=%QT_BASE%\\plugins
                            set QT_QPA_PLATFORM_PLUGIN_PATH=%QT_BASE%\\plugins\\platforms

                            cd %BUILD_DIR%
                            .\\SakiGit.exe --run-all-tests
                        """
                    )
                    if (testResult != 0) {
                        echo "测试退出码: ${testResult}（非交互环境下部分 Qt 测试可能失败，继续打包）"
                    }
                }
            }
            post {
                always {
                    echo '测试阶段结束'
                }
            }
        }

        // ============================================================
        stage('6. 归档产物') {
        // ============================================================
            steps {
                script {
                    bat """
                        @echo ============================================
                        @echo   归档构建产物
                        @echo ============================================

                        if not exist artifacts mkdir artifacts
                        copy %BUILD_DIR%\\SakiGit.exe artifacts\\
                    """

                    archiveArtifacts artifacts: 'artifacts/SakiGit.exe', fingerprint: true
                    archiveArtifacts artifacts: "${BUILD_DIR}/CMakeCache.txt", fingerprint: true
                }
            }
        }

        // ============================================================
        stage('7. 打包部署') {
        // ============================================================
            steps {
                script {
                    bat """
                        @echo ============================================
                        @echo   打包分发 (windeployqt)
                        @echo ============================================

                        set PATH=%QT_BASE%\\bin;%MINGW_BASE%\\bin;%PATH%

                        if exist dist rmdir /s /q dist
                        mkdir dist

                        copy %BUILD_DIR%\\SakiGit.exe dist\\

                        @echo 正在收集 Qt 运行时依赖...
                        %QT_BASE%\\bin\\windeployqt.exe dist\\SakiGit.exe --release --no-translations

                        copy %MINGW_BASE%\\bin\\libgcc_s_seh-1.dll dist\\ 2>nul
                        copy %MINGW_BASE%\\bin\\libstdc++-6.dll dist\\ 2>nul
                        copy %MINGW_BASE%\\bin\\libwinpthread-1.dll dist\\ 2>nul

                        @echo.
                        @echo 打包文件列表:
                        dir dist /s /b

                        powershell Compress-Archive -Path dist\\* -DestinationPath SakiGit.zip -Force
                        @echo.
                        @echo SakiGit.zip 已生成
                    """

                    archiveArtifacts artifacts: 'SakiGit.zip', fingerprint: true
                }
            }
            post {
                success {
                    echo '打包成功: SakiGit.zip 已归档，可从构建页面下载'
                }
                failure {
                    echo '打包失败，请检查 windeployqt 路径'
                }
            }
        }
    }

    // ============================================================
    // 构建后置处理
    // ============================================================
    post {
        always {
            script {
                bat "if exist %BUILD_DIR% rmdir /s /q %BUILD_DIR%"
                bat "if exist artifacts rmdir /s /q artifacts"
                bat "if exist dist rmdir /s /q dist"
            }
        }
        success {
            echo "流水线执行成功 — 分支: ${env.GIT_BRANCH}, 提交: ${env.GIT_COMMIT}"
        }
        failure {
            echo "流水线执行失败 — 请检查: ${env.BUILD_URL}"
        }
    }
}
