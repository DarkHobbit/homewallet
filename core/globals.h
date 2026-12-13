/* Home wallet
 *
 * Module: Global definitions
 *
 * Copyright 2016 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#ifndef GLOBALS_H
#define GLOBALS_H

#include <QDate>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <qnamespace.h>

#include "corehelpers.h"

// Common strings for translation unify
// Message boxes
#define S_ERROR QObject::tr("Error")
#define S_WARNING QObject::tr("Warning")
#define S_CONFIRM QObject::tr("Confirmation")
#define S_INFORM QObject::tr("Information")
// File ops
#define S_ALL_SUPPORTED QObject::tr("All supported files (%1)")
#define S_ALL_FILES QObject::tr("All files (*.*)")
#define S_ONE_FILETYPE QObject::tr("%1 file (%2)")
// Common errors, warnings and questions
#define S_READ_ERR QObject::tr("Can't read file\n%1")
#define S_WRITE_ERR QObject::tr("Can't write file\n%1")
#define S_EMPTY_FILE QObject::tr("No records found in file\n%1")
#define S_EMPTY_DB QObject::tr("No records found in database")
#define S_MKDIR_ERR QObject::tr("Can't create directory\n%1")
#define S_SEEK_ERR QObject::tr("Can't seek to %1 in file\n%2")
#define S_REC_NOT_SEL QObject::tr("Record not selected")
#define S_ONLY_ONE_REC QObject::tr("Group operation not implemented, select one record")
#define S_REC_NOT_REMOVABLE QObject::tr("Can't remove records from this table")
#define S_PREP_ERR QObject::tr("Prepare error: %1")
#define S_EXEC_ERR QObject::tr("Execute error: %1")
#define S_EMPTY_NAME QObject::tr("Name cannot be empty")
#define S_INTERNAL_ERR QObject::tr("Internal error")
#define S_ERR_MAIN_CURR_MISSING QObject::tr("Main currency not found")
#define S_ERR_REMOVE_NOT_EMPTY \
 QObject::tr("Category or subcategory contains child records.\nAt first, move it to another place")
#define S_REMOVE_CONFIRM QObject::tr("Do you really want to delete the selected items?")
#define S_MOVE_CONFIRM \
QObject::tr("Do you really want to move selected records to '%1'?")
#define S_MERGE_CONFIRM \
 QObject::tr("Do you really want to merge '%1' and '%2'?\nUnited record will be '%3'")
// Common import/export messages
#define S_READ_ONLY_FORMAT QObject::tr("This format is read only")
#define S_ERR_UNSUPPORTED_TAG \
    QObject::tr("Warning: record %1 has %2, not supported in this format.\nData will be lost")
#define S_ERR_EXTRA_TAG \
    QObject::tr("%1 %2 will be lost at record %3")
#define S_INFO_IMP_STAT \
    QObject::tr("%1 records has been processed")
#define S_ERR_EMPTY_EXPORT_SUBTYPES \
    QObject::tr("Select at least one export information type")
#define S_ERR_UNKNOWN_IMP_EX \
    QObject::tr("Unknown import/export error")
#define S_ERR_REC_NUM \
    QObject::tr("\nat record %1 from %2")
#define S_DUP_NOT_FOUND QObject::tr("duplicates not found")
// Status messages
#define SS_MODE QObject::tr("Mode: ")
#define SS_SORT_ON QObject::tr("sorted")
#define SS_SORT_OFF QObject::tr("not sorted")
// Data kinds
#define S_DK_EXPENSES QObject::tr("Expenses")
#define S_DK_INCOMES QObject::tr("Incomes")
#define S_DK_TRANSFER QObject::tr("Transfer")
#define S_DK_CURR_CONV QObject::tr("Currency conversion")
#define S_DK_LEND QObject::tr("Lend")
#define S_DK_BORROW QObject::tr("Borrow")
// Category kinds in add/edit (accusative case)
#define S_CK_ACCOUNT QObject::tr("account")
#define S_CK_EXP_CAT QObject::tr("expense category")
#define S_CK_INC_CAT QObject::tr("income category")
#define S_CK_TRANS_TYPE QObject::tr("transfer type")
// Actions
#define S_ACT_ADD QObject::tr("Add")
#define S_ACT_EDIT QObject::tr("Edit")
#define S_ACT_ORGANIZER QObject::tr("Organizer")
// Model item roles
#define SortStringRole Qt::UserRole
// Model common column names
#define S_COL_DATE QObject::tr("Date")
#define S_COL_ORDER_NUM QObject::tr("#")
#define S_COL_NAME QObject::tr("Name")
#define S_COL_SHORT_NAME QObject::tr("Sh.name")
#define S_COL_CATEGORY QObject::tr("Category")
#define S_COL_SUBCATEGORY QObject::tr("Subcategory")
#define S_COL_QUANTITY QObject::tr("Qty.")
#define S_COL_UNIT QObject::tr("Unit")
#define S_COL_SUM QObject::tr("Sum")
#define S_COL_CURRENCY QObject::tr("Cur.")
#define S_COL_ACCOUNT QObject::tr("Account")
#define S_COL_ATTENTION QObject::tr("At.")
#define S_COL_DESCRIPTION QObject::tr("Description")
#define S_COL_REC_NUM QObject::tr("Records")
// Additional column names for transfer
#define S_COL_FROM QObject::tr("From")
#define S_COL_TO QObject::tr("To")
// Additional column names for credits
#define S_COL_CLOSE_DATE QObject::tr("Close date")
#define S_COL_REMIND_DATE QObject::tr("Remind date")
#define S_COL_DEBTOR QObject::tr("Debtor")
#define S_COL_CREDITOR QObject::tr("Creditor")
#define S_COL_DOWN_PAY QObject::tr("Down pay")
#define S_COL_MONEY_BACK QObject::tr("Moneyback")
#define S_COL_REMAINING_DEBT QObject::tr("Remaining")
#define S_COL_RATE QObject::tr("Rate")
#define S_COL_PERIOD QObject::tr("Period")
#define S_COL_IS_CLOSED QObject::tr("Closed")
// Additional column names for import candidates
#define S_COL_SOURCE QObject::tr("Source")
#define S_COL_ALIAS QObject::tr("Alias")
// Pseudo-name for all categories/subcategoried
#define S_ALL_CAT QObject::tr("<All>")
#define S_CAT_OTHER QObject::tr("Other")

struct Account {
    QDate openDate;
    QString name;
};

const int gd_defaultAmountDelta = 2; //TODO ===vvv
extern
struct GlobalConfig {
    // View
    bool showTableGrid;
    bool showLineNumbers;
    bool resizeTableRowsToContents;
    bool showSumsWithCurrency;
    bool useTableAlternateColors;
    bool useSystemStyle;
    bool useSystemDialogs;
    bool useSystemFontsAndColors;
    QString tableFont, gridColor1, gridColor2;
    QString style;
    // Locale
    QString dateFormat, timeFormat;
    bool useSystemDateTimeFormat;
    // Filter
    bool applyQuickFilterImmediately;
    enum FilterDatesOnStartup {
        fdShowAllRecords,
        fdRestorePrevRange,
        fdShowLastNMonths
    } filterDatesOnStartup;
    int monthsInFilter;
    bool saveCategoriesInFilter;
    bool enableSorting;
    // Session-specific data from command line
    bool fullScreenMode; // Maximize main window at startup
    bool debugDataMode;  // Create debug data at startup
} gd;

// Enumerations
extern EnumSetting enFilterDatesOnStartup;

#endif // GLOBALS_H
