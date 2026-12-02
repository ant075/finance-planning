#pragma once
#include <QSortFilterProxyModel>
class ExpensesSortFilterProxyModel : public QSortFilterProxyModel
{
public:
    explicit ExpensesSortFilterProxyModel(QObject *parent = nullptr) : QSortFilterProxyModel(parent) {}
protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;
};
