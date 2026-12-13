/* Home Wallet
 *
 * Module: Dialog for dictionary record add/edit
 *
 * Copyright 2026 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#include <QHeaderView>
#include <QToolButton>

#include "accountdialog.h"
#include "globals.h"
#include "miscdialogs.h"
#include "ui_simpledictdialog.h"

#include <QMessageBox>

AccountDialog::AccountDialog(bool isEdit, HwDatabase *db, QWidget *parent)
    :SimpleDictDialog("hw_account", S_CK_ACCOUNT, isEdit, db, parent)
{
    dtOpened = new QDateEdit(QDate::currentDate(), this);
    ui->formLayout->insertRow(2, new QLabel(QObject::tr("Opened")), dtOpened);
    twStartBalance = new QTableWidget(0, 2);
    twStartBalance->setHorizontalHeaderLabels({S_COL_CURRENCY, S_COL_SUM});
    ui->formLayout->insertRow(3, twStartBalance);

    // Start balance management buttons
    QToolButton *btnAddBalanceItem = new QToolButton(this);
    QPixmap icoAdd(":/res/../img/32x32/add_32x32.png");
    btnAddBalanceItem->setIcon(icoAdd);
    btnAddBalanceItem->setShortcut(Qt::Key_Insert); // TODO hotkey not works
    ui->buttonBox->addButton(btnAddBalanceItem, QDialogButtonBox::HelpRole);
    connect(btnAddBalanceItem, SIGNAL(clicked(bool)), this, SLOT(addBalanceItem()));
    QToolButton *btnRemoveBalanceItem = new QToolButton(this);
    QPixmap icoRemove(":/res/../img/32x32/remove_32x32.png");
    btnRemoveBalanceItem->setIcon(icoRemove);
    btnAddBalanceItem->setShortcut(Qt::Key_Delete); // TODO hotkey not works
    ui->buttonBox->addButton(btnRemoveBalanceItem, QDialogButtonBox::HelpRole);
    connect(btnRemoveBalanceItem, SIGNAL(clicked(bool)), this, SLOT(removeBalanceItem()));
}

int AccountDialog::addRecord()
{
    if (exec() != QDialog::Accepted)
        return -1;
    HwDatabase::MultiCurrById startBalance;
    getStartBalance(startBalance);
    // TODO
    //return m_db->addAccount(getName(), getDescription(), dtOpened->dateTime(), startBalance);
    return -1; //===>
}

void AccountDialog::showEvent(QShowEvent *)
{
    setFixedSize(QSize(width(), height()*4/3));
    setMinimumSize(QSize(width(), height()*4/3));
    int tblColWidth = twStartBalance->width()/2-10;
    twStartBalance->setColumnWidth(0, tblColWidth);
    twStartBalance->setColumnWidth(1, tblColWidth);
}

void AccountDialog::addBalanceItem()
{
    // TODO createBalanceItemDialog
}

void AccountDialog::removeBalanceItem()
{
    // Check if hw_acc_hist records exists
    bool childrenExists = true; // TODO
    if (childrenExists) {
        QMessageBox::critical(0, S_ERROR,
            tr("Balance item with history can't be removed"));
    }
    // TODO createBalanceItemDialog
}

void AccountDialog::getStartBalance(HwDatabase::MultiCurrById &startBalance)
{
    // TODO
}
