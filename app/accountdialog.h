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

#ifndef ACCOUNTDIALOG_H
#define ACCOUNTDIALOG_H

#include <QDateEdit>
#include <QTableWidget>

#include "hwdatabase.h"
#include "simpledictdialog.h"

class AccountDialog: public SimpleDictDialog {
    Q_OBJECT

public:
    AccountDialog(bool isEdit, HwDatabase* db, QWidget *parent = nullptr);
    int addRecord();
    //bool editRecord(int idAcc);
protected slots:
    virtual void showEvent(QShowEvent*) override;
    void addBalanceItem();
    void removeBalanceItem();
private:
    QDateEdit* dtOpened;
    QTableWidget* twStartBalance;
    void getStartBalance(HwDatabase::MultiCurrById& startBalance);
    // Get start balance

};

#endif // ACCOUNTDIALOG_H
