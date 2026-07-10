#ifndef MERGETOOLSERVICE_H
#define MERGETOOLSERVICE_H

#include "domain/MergeFileContent.h"
#include "infrastructure/result.h"

#include <QString>

class GitService;

class MergeToolService
{
public:
    explicit MergeToolService(GitService* gitService);

    // 读取三方内容（base/ours/theirs）
    Result<MergeFileContent> loadThreeWayContent(const QString& repoPath,
                                                  const QString& filePath) const;

    // 保存用户解决后的文件内容
    Result<void> saveResolvedContent(const QString& repoPath,
                                      const QString& filePath,
                                      const QString& content) const;

private:
    GitService* gitService_;
};

#endif // MERGETOOLSERVICE_H
