/* Home Wallet
 *
 * Module: Widget helpers
 *
 * Copyright 2024 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#ifndef HELPERS_H
#define HELPERS_H

#include <QAbstractItemModel>
#include <QComboBox>
#include <QFileDialog>
#include <QListWidget>
#include <QSortFilterProxyModel>
#include <QSqlQueryModel>
#include <QStringList>
#include <QTableView>

#include "formats/fileformat.h"
#include "filteredquerymodel.h"
#include "genericdatabase.h"

#define GUI_DB_CHK(action, q) \
{ \
        if (!(action)) \
    { \
            QMessageBox::critical(0, S_ERROR, q.lastError().text()); \
            return; \
    } \
}
#define GUI_DB_CHK_BOOL(action, q) \
{ \
        if (!(action)) \
    { \
            QMessageBox::critical(0, S_ERROR, q.lastError().text()); \
            return false; \
    } \
}

QStringList getListItems(QListWidget* list);
void fillComboByDict(QComboBox* combo, GenericDatabase::DictColl coll, bool addAllItem);
QVariant currentComboData(QComboBox* combo, int role = Qt::UserRole);
int getComboCurrentId(QComboBox* combo);
// setSimilarComboText() assumes that combo box items sorted alphabetically
void setSimilarComboText(QComboBox* combo, const QString& pattern);
// Set color/font for each table view
void updateTableConfig(QTableView* table);
void updateOneView(QTableView* view, bool isDatabaseView);
// Unify use native/system dialogs settings
QFileDialog::Option dontUseNativeDialog();

void processImpExErrors(FileFormat* f, bool res, const QString& path);
void processImpExSuccess(FileFormat* f);


// Second base class for widgets with QTableView-s and proxy models
// Can be used with QMainWindow, QWidget, etc.
class SelecTables {
public:
    SelecTables();
protected:
    // Potentially unsafe pointers (covered by activeTab() in all changed)
    QAbstractItemView *activeView;
    // End of potentially unsafe pointers
    QModelIndexList selection;
    void prepareModel(FilteredQueryModel* source, QSortFilterProxyModel *proxy, QTableView* view, const QString& nameForDebug, bool customSorting);
    void prepareBaseModel(QAbstractItemModel* source, QSortFilterProxyModel *proxy, QAbstractItemView* view, const QString& nameForDebug, bool customSorting);
    virtual bool checkSelection(bool errorIfNoSelected = true, bool onlyOneRowAllowed = false);
};

class SelecTablesPair : public SelecTables {
public:
    SelecTablesPair();
protected:
    // Potentially unsafe pointers (covered by activeTab() in all changed)
    QAbstractItemView *oppositeView;
    // End of potentially unsafe pointers
    QModelIndexList oppositeSelection;
    virtual bool checkSelection(bool errorIfNoSelected = true, bool onlyOneRowAllowed = false) override;
};

#endif // HELPERS_H
