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

#include "globals.h"
#include "miscdialogs.h"

SimpleDictDialog *createIncExpCategoryDialog(bool isExpense, bool isEdit, HwDatabase *db, QWidget *parent)
{
    return new SimpleDictDialog(
        isExpense ? "hw_ex_cat" : "hw_in_cat",
        isExpense ? S_CK_EXP_CAT : S_CK_INC_CAT,
        isEdit, db, parent);
}

SimpleDictDialog *createTransferTypeDialog(bool isEdit, HwDatabase *db, QWidget *parent)
{
    return new SimpleDictDialog(
        "hw_transfer_type", S_CK_TRANS_TYPE,
        isEdit, db, parent);
}
