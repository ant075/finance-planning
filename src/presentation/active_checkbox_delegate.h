#pragma once

#include <QStyledItemDelegate>

class ActiveCheckBoxDelegate : public QStyledItemDelegate
{
public:
    explicit ActiveCheckBoxDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    bool editorEvent(QEvent *event, QAbstractItemModel *model,
                     const QStyleOptionViewItem &option,
                     const QModelIndex &index) override;

private:
    QRect indicatorRect(const QStyleOptionViewItem &option) const;
};
