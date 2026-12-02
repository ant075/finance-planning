#include "expenses_table_model.h"
#include <QBrush>
#include <QColor>
#include <QStringList>

ExpensesTableModel::ExpensesTableModel(QObject *parent) : QAbstractTableModel(parent) {}

void ExpensesTableModel::setExpenses(std::vector<Expense> expenses,
                                     int targetPeriod) {
    beginResetModel();
    expenses_ = std::move(expenses);
    asEntered_ = targetPeriod < 0;
    if (!asEntered_)
        targetPeriod_ = static_cast<Period>(targetPeriod);
    endResetModel();
}

const Expense *ExpensesTableModel::expenseAt(int row) const {
    if (row < 0 || row >= static_cast<int>(expenses_.size()))
        return nullptr;
    return &expenses_[static_cast<std::size_t>(row)];
}

RationalMoney ExpensesTableModel::activeTotal() const {
    RationalMoney total;
    for (const auto &expense : expenses_)
        if (expense.isActive)
            total = total + (asEntered_
                             ? RationalMoney::fromMoney(expense.amount)
                             : converter_.convert(expense.amount, expense.period,
                                                  targetPeriod_));
    return total;
}

int ExpensesTableModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(expenses_.size());
}
int ExpensesTableModel::columnCount(const QModelIndex &parent) const {
    Q_UNUSED(parent);
    return 5;
}

QVariant ExpensesTableModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= static_cast<int>(expenses_.size()))
        return {};
    const auto &expense = expenses_[static_cast<std::size_t>(index.row())];
    if (role == Qt::CheckStateRole && index.column() == ActiveColumn)
        return expense.isActive ? Qt::Checked : Qt::Unchecked;
    if (role == Qt::BackgroundRole && !expense.isActive)
        return QBrush(QColor(235, 235, 235));
    if (role == Qt::UserRole)
        return QVariant::fromValue<qlonglong>(expense.id);
    if (role == Qt::TextAlignmentRole) {
        if (index.column() == AmountColumn) {
            return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
        }
    }
    if (role != Qt::DisplayRole)
        return {};
    switch (index.column()) {
    case NameColumn:
        return QString::fromStdString(expense.name);
    case AmountColumn:
        return QString::fromStdString(
                    (asEntered_ ? RationalMoney::fromMoney(expense.amount)
                                : converter_.convert(expense.amount, expense.period,
                                                     targetPeriod_))
                    .roundToMoney()
                    .toDecimalString());
    case PeriodColumn:
        return QString::fromUtf8(periodName(expense.period).data());
    case TagsColumn: {
        QStringList names;
        for (const auto &tag : expense.tags)
            names << QString::fromStdString(tag.name);
        return names.join(", ");
    }
    default:
        return {};
    }
}

bool ExpensesTableModel::setData(const QModelIndex &index,
                                 const QVariant &value, int role) {
    if (!index.isValid() || index.column() != ActiveColumn ||
            role != Qt::CheckStateRole)
        return false;
    auto &expense = expenses_[static_cast<std::size_t>(index.row())];
    const bool active = value.toInt() == Qt::Checked;
    if (expense.isActive == active)
        return true;
    expense.isActive = active;
    emit dataChanged(index, index, {Qt::CheckStateRole, Qt::BackgroundRole});
    emit activeChanged(expense.id, active);
    return true;
}

Qt::ItemFlags ExpensesTableModel::flags(const QModelIndex &index) const {
    if (!index.isValid())
        return Qt::NoItemFlags;
    auto flags = QAbstractTableModel::flags(index);
    if (index.column() == ActiveColumn)
        flags |= Qt::ItemIsUserCheckable;
    return flags;
}

QVariant ExpensesTableModel::headerData(int section,
                                        Qt::Orientation orientation,
                                        int role) const {
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        static const char *headers[] = {"Активна", "Название", "Сумма", "Период",
                                        "Теги"};
        return headers[section];
    }
    return QAbstractTableModel::headerData(section, orientation, role);
}
