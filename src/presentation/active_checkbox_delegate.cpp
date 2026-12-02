#include "active_checkbox_delegate.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionButton>

QRect ActiveCheckBoxDelegate::indicatorRect(
        const QStyleOptionViewItem &option) const {
    QStyle *style =
            option.widget ? option.widget->style() : QApplication::style();
    const int width =
            style->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, option.widget);
    const int height =
            style->pixelMetric(QStyle::PM_IndicatorHeight, nullptr, option.widget);
    return QRect(option.rect.center().x() - width / 2,
                 option.rect.center().y() - height / 2, width, height);
}

void ActiveCheckBoxDelegate::paint(QPainter *painter,
                                   const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const {
    QBrush background;
    if (option.state & QStyle::State_Selected)
        background = option.palette.brush(QPalette::Highlight);
    else
        background = index.data(Qt::BackgroundRole).value<QBrush>();
    if (!background.style())
        background = option.palette.brush(QPalette::Base);
    painter->fillRect(option.rect, background);

    const QRect rect = indicatorRect(option).adjusted(1, 1, -1, -1);
    const bool checked = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;
    const bool selected = option.state & QStyle::State_Selected;
    const QColor boxColor = selected ? option.palette.highlightedText().color()
                                     : option.palette.base().color();
    const QColor borderColor = selected
            ? option.palette.highlightedText().color()
            : option.palette.mid().color();
    const QColor markColor = selected ? option.palette.highlight().color()
                                      : option.palette.text().color();

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(borderColor, 1));
    painter->setBrush(boxColor);
    painter->drawRoundedRect(rect, 2, 2);
    if (checked) {
        QPen markPen(markColor, 2);
        markPen.setCapStyle(Qt::RoundCap);
        markPen.setJoinStyle(Qt::RoundJoin);
        painter->setPen(markPen);
        const QPointF left(rect.left() + rect.width() * 0.22,
                           rect.top() + rect.height() * 0.53);
        const QPointF middle(rect.left() + rect.width() * 0.43,
                             rect.top() + rect.height() * 0.73);
        const QPointF right(rect.left() + rect.width() * 0.80,
                            rect.top() + rect.height() * 0.28);
        painter->drawLine(left, middle);
        painter->drawLine(middle, right);
    }
    painter->restore();
}

bool ActiveCheckBoxDelegate::editorEvent(QEvent *event,
                                         QAbstractItemModel *model,
                                         const QStyleOptionViewItem &option,
                                         const QModelIndex &index) {
    if (!(index.flags() & Qt::ItemIsUserCheckable) ||
            !(index.flags() & Qt::ItemIsEnabled))
        return false;

    bool toggle = false;
    if (event->type() == QEvent::MouseButtonRelease) {
        const auto *mouseEvent = static_cast<QMouseEvent *>(event);
        toggle = mouseEvent->button() == Qt::LeftButton &&
                indicatorRect(option).contains(mouseEvent->pos());
    } else if (event->type() == QEvent::KeyPress) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        toggle =
                keyEvent->key() == Qt::Key_Space || keyEvent->key() == Qt::Key_Select;
    }

    if (!toggle)
        return false;

    const bool checked = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;
    return model->setData(index, checked ? Qt::Unchecked : Qt::Checked,
                          Qt::CheckStateRole);
}
