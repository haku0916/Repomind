pipeline {
    agent any

    // ============================================================
    // 全局环境变量 —— 按 Jenkins 机器上的实际路径修改
    // ============================================================
    environment {
        // Qt 安装路径
        QT_VERSION    = '6.11.1'
        QT_BASE       = "C:\\Qt\\${QT_VERSION}\\mingw_64"

        // Qt 捆绑的 MinGW 13.1.0 工具链
        MINGW_BASE    = 'C:\\Qt\\Tools\\mingw1310_64'

        // CMake 安装路径
        CMAKE_HOME     = 'C:\\Program Files\\CMake'

        // Git 安装路径（可能因机器而异）
        GIT_HOME       = 'D:\\Program Files\\Git'

        // 构建参数
        CMAKE_GENERATOR = 'MinGW Makefiles'
        BUILD_DIR       = 'build_jenkins'
    }

    // ============================================================
    // 手动触发时可选择构建类型
    // ============================================================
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
                    // 将 Qt MinGW 和 CMake 置于 PATH 最前面，避免与系统
                    // 自带的 TDM-GCC / 旧版 MinGW 冲突
                    env.PATH = "${env.MINGW_BASE}\\bin;" +
                               "${env.CMAKE_HOME}\\bin;" +
                               "${env.GIT_HOME}\\bin;" +
                               "${env.QT_BASE}\\bin;" +
                               env.PATH

                    bat '''
                        @echo ============================================
                        @echo   RepoMind CI/CD — 环境检查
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
                    // 清理旧构建目录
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
                    @echo   编译 RepoMind (%BUILD_TYPE%)
                    @echo ============================================

                    cmake --build %BUILD_DIR% --parallel --config %BUILD_TYPE%
                """
            }
            post {
                success {
                    echo "编译成功: %BUILD_DIR%\\RepoMind.exe"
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
                    bat """
                        @echo ============================================
                        @echo   运行测试套件
                        @echo ============================================

                        REM 确保 Qt DLL 和 MinGW 运行时在 PATH 中
                        set PATH=%QT_BASE%\\bin;%MINGW_BASE%\\bin;%PATH%

                        REM 先确认可执行文件位置
                        dir /s /b %BUILD_DIR%\\*.exe

                        REM 使用工作区绝对路径启动
                        %WORKSPACE%\\%BUILD_DIR%\\RepoMind.exe --run-all-tests
                    """
                }
            }
            post {
                always {
                    echo '测试阶段结束'
                }
                failure {
                    echo '部分测试未通过，请检查上方输出'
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
                        copy %BUILD_DIR%\\RepoMind.exe artifacts\\
                    """

                    archiveArtifacts artifacts: 'artifacts/RepoMind.exe', fingerprint: true
                    archiveArtifacts artifacts: "${BUILD_DIR}/CMakeCache.txt", fingerprint: true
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
                // 清理构建目录以释放磁盘空间
                bat "if exist %BUILD_DIR% rmdir /s /q %BUILD_DIR%"
                bat "if exist artifacts rmdir /s /q artifacts"
            }
        }
        success {
            echo "流水线执行成功 — 分支: ${env.GIT_BRANCH}, 提交: ${env.GIT_COMMIT}"
            // 如需邮件通知，取消下面的注释并配置正确的收件地址：
            // emailext(
            //     subject: "[RepoMind CI] 构建成功 — ${env.BUILD_TAG}",
            //     body: "分支: ${env.GIT_BRANCH}\n提交: ${env.GIT_COMMIT}\n日志: ${env.BUILD_URL}",
            //     to: 'dev-team@example.com'
            // )
        }
        failure {
            echo "流水线执行失败 — 请检查: ${env.BUILD_URL}"
            // emailext(
            //     subject: "[RepoMind CI] ⚠️ 构建失败 — ${env.BUILD_TAG}",
            //     body: "分支: ${env.GIT_BRANCH}\n提交: ${env.GIT_COMMIT}\n日志: ${env.BUILD_URL}",
            //     to: 'dev-team@example.com'
            // )
        }
    }
}
