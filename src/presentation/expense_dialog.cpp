#include "expense_dialog.h"
#include "ui_expense_dialog.h"
#include <QMessageBox>

ExpenseDialog::ExpenseDialog(QWidget *parent) : QDialog(parent)
{
    setup(nullptr);
}

ExpenseDialog::ExpenseDialog(const Expense &expense, QWidget *parent) : QDialog(parent)
{
    setup(&expense);
}

ExpenseDialog::~ExpenseDialog()
{
    delete ui_;
}

void ExpenseDialog::setup(const Expense *initial)
{
    ui_ = new Ui::ExpenseDialog;
    ui_->setupUi(this);
    setWindowTitle(initial ? "Изменить статью" : "Новая статья");

    for (auto period : allPeriods)
        ui_->periodComboBox->addItem(QString::fromUtf8(periodName(period).data()),
                                     static_cast<int>(period));

    if (initial) {
        ui_->nameEdit->setText(QString::fromStdString(initial->name));
        ui_->amountEdit->setText(QString::fromStdString(initial->amount.toDecimalString()));
        ui_->periodComboBox->setCurrentIndex(
            ui_->periodComboBox->findData(static_cast<int>(initial->period)));
        ui_->isActiveCheckBox->setChecked(initial->isActive);
        for (const auto &tag : initial->tags)
            ui_->tagsList->addItem(QString::fromStdString(tag.name));
    }

    connect(ui_->addTagButton, &QPushButton::clicked, this, &ExpenseDialog::addTag);
    connect(ui_->tagInput, &QLineEdit::returnPressed, this, &ExpenseDialog::addTag);
    connect(ui_->removeTagButton, &QPushButton::clicked, this, [this] {
        delete ui_->tagsList->takeItem(ui_->tagsList->currentRow());
    });
    connect(ui_->buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(ui_->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    ui_->nameEdit->setFocus();
}

void ExpenseDialog::addTag()
{
    const QString value = ui_->tagInput->text().trimmed();
    if (value.isEmpty())
        return;
    for (int i = 0; i < ui_->tagsList->count(); ++i) {
        if (ui_->tagsList->item(i)->text().compare(value, Qt::CaseInsensitive) == 0)
            return;
    }
    ui_->tagsList->addItem(value);
    ui_->tagInput->clear();
    ui_->tagInput->setFocus();
}

Expense ExpenseDialog::expense() const
{
    Expense result;
    result.name = ui_->nameEdit->text().trimmed().toStdString();
    result.amount = Money::fromDecimalString(
        ui_->amountEdit->text().replace(',', '.').toStdString());
    result.period = static_cast<Period>(ui_->periodComboBox->currentData().toInt());
    result.isActive = ui_->isActiveCheckBox->isChecked();
    for (int i = 0; i < ui_->tagsList->count(); ++i)
        result.tags.push_back({0, ui_->tagsList->item(i)->text().toStdString()});
    return result;
}
