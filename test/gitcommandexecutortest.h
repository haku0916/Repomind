#ifndef GITCOMMANDEXECUTORTEST_H
#define GITCOMMANDEXECUTORTEST_H

#include "infrastructure/gitcommandexecutor.h"

#include <QString>

class GitCommandExecutorTest
{
public:
    GitCommandExecutorTest();

    // 依次执行本测试类中的全部检查，全部通过返回 true
    bool runAll(QString* errorMessage = nullptr);

    // 检查 git --version 是否能执行
    bool gitVersionCanExecute(QString* errorMessage = nullptr) const;

    // 检查无效 git 命令是否能返回错误
    bool invalidGitCommandReturnsError(QString* errorMessage = nullptr) const;

    // 检查普通目录执行 git status 是否能正确报错
    bool gitStatusFailsInNormalDirectory(QString* errorMessage = nullptr) const;

    // 检查测试仓库执行 git status 是否正常
    bool gitStatusWorksInTestRepository(QString* errorMessage = nullptr) const;

private:
    // 创建一个临时 Git 仓库，供 status 等命令测试使用
    bool initializeRepository(const QString& repositoryPath, QString* errorMessage = nullptr) const;

    // 写入失败原因并返回 false，减少测试分支里的重复代码
    bool fail(QString* errorMessage, const QString& message) const;

private:
    GitCommandExecutor m_executor;
};

#endif // GITCOMMANDEXECUTORTEST_H
