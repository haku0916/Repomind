#ifndef STASHCONTROLLER_H
#define STASHCONTROLLER_H

#include "infrastructure/result.h"

#include <QObject>
#include <QString>

class StashListModel;
class StashService;

class StashController : public QObject
{
    Q_OBJECT

public:
    explicit StashController(StashService* stashService,
                             StashListModel* stashListModel,
                             QObject* parent = nullptr);

    void loadStashes(const QString& repoPath);
    Result<void> saveStash(const QString& repoPath, const QString& message);
    Result<void> applyStash(const QString& repoPath, int index);
    Result<void> dropStash(const QString& repoPath, int index);

    StashListModel* stashListModel() const;
    void clear();

signals:
    void stashesLoaded(bool success, const QString& errorMessage);
    void operationFinished(const QString& operation, bool success, const QString& errorMessage);
    void errorOccurred(const QString& operation, const QString& errorMessage);

private:
    StashService* m_stashService;
    StashListModel* m_stashListModel;
};

#endif // STASHCONTROLLER_H
