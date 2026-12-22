/* Home Wallet
 *
 * Module: Dialog for interactive import
 *
 * Copyright 2025 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */
#ifndef POSTIMPORTDIALOG_H
#define POSTIMPORTDIALOG_H

#include <QDialog>
#include <QMenu>
#include <QTableView>

#include "hwdatabase.h"
#include "formats/interactiveformat.h"
#include "importmodelset.h"

namespace Ui {
class PostImportDialog;
}

class PostImportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PostImportDialog(QWidget *parent);
    ~PostImportDialog();
    void setData(InteractiveFormat* _intFile, const QString& _path, HwDatabase* _db);

protected:
    bool eventFilter(QObject *obj, QEvent *event);

private:
    Ui::PostImportDialog *ui;
    InteractiveFormat* intFile;
    QString path;
    HwDatabase* db;
    ImportModelSet* mSet;
    // Potentially unsafe pointers (covered by activeTab() in all changed)
    ImportCandidatesModel* activeModel;
    QTableView* activeView;
    // End of potentially unsafe pointers
    QMenu* menuDup;

    virtual void showEvent(QShowEvent*);
    void checkActiveTab();
    int mappedCurrentRow();
    void updateView();
    void updateStat();
private slots:
    void selectionChanged();
    void setOkAccessibility();
    void on_actExpCandState_triggered();
    void on_btnAddAlias_clicked();
    void on_actAddAlias_triggered();
    void on_actAddSubCategory_triggered();
    void on_actAddDefaultUnit_triggered();
    void on_btnQuickFilter_clicked();
    void on_actFilter_triggered();
    void on_actResolveAmbiguity_triggered();
    void on_actShowDups_triggered();
    void on_cbShowOnlyProblematic_stateChanged(int);
    void on_actConfirmDup_triggered();
    void on_actNotDup_triggered();
    void on_btnOrganizer_clicked();
};

#endif // POSTIMPORTDIALOG_H
