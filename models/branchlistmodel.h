#ifndef BRANCHLISTMODEL_H
#define BRANCHLISTMODEL_H

#include "domain/branch.h"

#include <QAbstractListModel>
#include <QHash>
#include <QModelIndex>
#include <QVariant>
#include <vector>

// 分支列表模型——将 std::vector<Branch> 包装为 QAbstractListModel，
// 供 BranchesPage / BranchController 直接绑定显示。
class BranchListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    // 视图层可读取的自定义数据角色
    enum Role {
        NameRole = Qt::UserRole + 1, // 分支名称（DisplayRole 同）
        IsCurrentRole,               // 是否为当前分支 (bool)
        IsRemoteRole                 // 是否为远程分支 (bool)
    };

    explicit BranchListModel(QObject* parent = nullptr);

    // QAbstractListModel 接口
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // 整体替换分支列表
    void setBranches(const std::vector<Branch>& branches);

    // 获取指定行的分支对象；行无效时返回空 Branch
    Branch branchAt(int row) const;

    // 获取指定行的分支名称（短名）
    QString branchNameAt(int row) const;

    // 清空分支列表
    void clear();

private:
    std::vector<Branch> branches_; // 当前持有的分支列表
};

#endif // BRANCHLISTMODEL_H
