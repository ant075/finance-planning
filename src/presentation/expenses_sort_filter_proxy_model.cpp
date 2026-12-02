#include "expenses_sort_filter_proxy_model.h"
#include <QString>
bool ExpensesSortFilterProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (left.column() == 0) return sourceModel()->data(left, Qt::CheckStateRole).toInt() < sourceModel()->data(right, Qt::CheckStateRole).toInt();
    return sourceModel()->data(left, Qt::DisplayRole).toString().localeAwareCompare(sourceModel()->data(right, Qt::DisplayRole).toString()) < 0;
}
