/* Home Wallet
 *
 * Module: Miscellaneous dialogs
 *
 * Copyright 2026 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#ifndef MISCDIALOGS_H
#define MISCDIALOGS_H

#include "simpledictdialog.h"

SimpleDictDialog* createIncExpCategoryDialog(bool isExpense, bool isEdit, HwDatabase* db, QWidget *parent = nullptr);
SimpleDictDialog* createTransferTypeDialog(bool isEdit, HwDatabase* db, QWidget *parent = nullptr);

#endif // MISCDIALOGS_H
