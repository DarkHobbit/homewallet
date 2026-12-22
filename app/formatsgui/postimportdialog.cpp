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

#include <QDialogButtonBox>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPushButton>

#include "adddefaultunitdialog.h"
#include "aliasdialog.h"
#include "categoryorganizerwindow.h"
#include "formats/commonexpimpdef.h"
#include "globals.h"
#include "helpers.h"
#include "postimportdialog.h"
#include "subcategorydialog.h"
#include "ui_postimportdialog.h"

PostImportDialog::PostImportDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PostImportDialog),
    mSet(0), activeModel(0), activeView(0)
{
    ui->setupUi(this);
    // Context menus
    menuDup = new QMenu();
    menuDup->insertAction(0, ui->actShowDups);
    menuDup->insertAction(0, ui->actConfirmDup);
    menuDup->insertAction(0, ui->actNotDup);
    menuDup->menuAction()->setText(tr("Duplicates"));

    ui->tableExpenses->insertAction(0, ui->actExpCandState);
    ui->tableExpenses->insertAction(0, ui->actAddAlias);
    ui->tableExpenses->insertAction(0, ui->actAddSubCategory);
    ui->tableExpenses->insertAction(0, ui->actAddDefaultUnit);
    ui->tableExpenses->insertAction(0, ui->actResolveAmbiguity);
    ui->tableExpenses->insertAction(0, menuDup->menuAction());

    ui->tableIncomes->insertAction(0, ui->actExpCandState);
    ui->tableIncomes->insertAction(0, ui->actAddAlias);
    ui->tableIncomes->insertAction(0, ui->actAddSubCategory);
    ui->tableIncomes->insertAction(0, ui->actAddDefaultUnit);
    ui->tableIncomes->insertAction(0, ui->actResolveAmbiguity);
    ui->tableIncomes->insertAction(0, menuDup->menuAction());

    ui->tableTransfer->insertAction(0, ui->actExpCandState);
    ui->tableTransfer->insertAction(0, ui->actAddAlias);
    ui->tableTransfer->insertAction(0, menuDup->menuAction());

    ui->tableUnknown->insertAction(0, ui->actExpCandState);

    // Filter
    ui->leQuickFilter->installEventFilter(this);
    addAction(ui->actFilter);
}

PostImportDialog::~PostImportDialog()
{
    delete menuDup;
    delete ui;
}

void PostImportDialog::setData(InteractiveFormat* _intFile, const QString& _path, HwDatabase* _db)
{
    intFile = _intFile;
    path = _path;
    db = _db;
    if (!path.isEmpty())
        setWindowTitle(windowTitle() + " - " + path);

    mSet = new ImportModelSet(&_intFile->candidates, this);
    ui->tableExpenses->setModel(mSet->proxyExpense);
    ui->tableIncomes->setModel(mSet->proxyIncome);
    ui->tableTransfer->setModel(mSet->proxyTransfer);
    ui->tableUnknown->setModel(mSet->proxyUnknown);

    connect(ui->tableExpenses->selectionModel(), SIGNAL(selectionChanged(QItemSelection,QItemSelection)), this, SLOT(selectionChanged()));
    connect(ui->tableIncomes->selectionModel(), SIGNAL(selectionChanged(QItemSelection,QItemSelection)), this, SLOT(selectionChanged()));
    connect(ui->tableTransfer->selectionModel(), SIGNAL(selectionChanged(QItemSelection,QItemSelection)), this, SLOT(selectionChanged()));
    connect(ui->tabWidget, SIGNAL(currentChanged(int)), this, SLOT(selectionChanged()));

    updateStat();
    ui->btnAddAlias->setShortcut(Qt::Key_Insert);
    connect(mSet->mdlExpense,
            SIGNAL(dataChanged(QModelIndex,QModelIndex,QVector)),
            this, SLOT(selectionChanged()));    
    // TODO debt, cred
    selectionChanged();
}

bool PostImportDialog::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *kEv = static_cast<QKeyEvent *>(event);
        if (kEv->key()==Qt::Key_Enter || kEv->key()==Qt::Key_Return) {
            if (focusWidget()==ui->leQuickFilter)
                on_btnQuickFilter_clicked();
        }
        else
            return false;
        return true;
    } else // default
        return QObject::eventFilter(obj, event);
}

void PostImportDialog::showEvent(QShowEvent*)
{
    updateTableConfig(ui->tableExpenses);
    updateTableConfig(ui->tableIncomes);
    updateTableConfig(ui->tableUnknown);
    updateView();
    ui->tableExpenses->resizeColumnsToContents();
    ui->tableIncomes->resizeColumnsToContents();
    ui->tableTransfer->resizeColumnsToContents();
    ui->tableUnknown->resizeColumnsToContents();
    // Try to reduce source string
    ui->tableExpenses->setColumnWidth(1, ui->tableExpenses->columnWidth(5));
    ui->tableIncomes->setColumnWidth(1, ui->tableIncomes->columnWidth(5));
}

void PostImportDialog::updateView()
{
    if (!intFile->analyzeCandidates(*db)) {
        processImpExErrors(intFile, false, path);
        return;
    }
    mSet->updateModels();
    updateOneView(ui->tableExpenses, false);
    updateOneView(ui->tableIncomes, false);
    updateOneView(ui->tableTransfer, false);
    updateOneView(ui->tableUnknown, false);
    updateStat();
}

void PostImportDialog::updateStat()
{
    ui->lbStat->setText(mSet->stat());
    setOkAccessibility();
}

void PostImportDialog::selectionChanged()
{
    checkActiveTab();
    if (!activeModel || !activeView)
        return;

    int r = mappedCurrentRow();
    if (r==-1) {
        ui->actExpCandState->setEnabled(false);
        ui->btnAddAlias->setEnabled(false);
        ui->actAddAlias->setEnabled(false);
        ui->actResolveAmbiguity->setEnabled(false);
        ui->actAddDefaultUnit->setEnabled(false);
        return;
    }

    // set actions accessibility
    ImpRecCandidate* c = activeModel->cand(r);
    ui->actExpCandState->setEnabled(true);
    ui->btnAddAlias->setEnabled(c->needAddAlias());
    ui->actAddAlias->setEnabled(c->needAddAlias());
    ui->actResolveAmbiguity->setEnabled(c->state==ImpRecCandidate::AmbiguousSubCategory);
    ui->actAddDefaultUnit->setEnabled(c->unitName.isEmpty());
    menuDup->setEnabled(c->state==ImpRecCandidate::PossiblyDup);
}

void PostImportDialog::checkActiveTab()
{
    QWidget* curW = ui->tabWidget->currentWidget();
    if (curW==ui->tabExpenses) {
        activeModel = mSet->mdlExpense;
        activeView = ui->tableExpenses;
    }
    else if (curW==ui->tabIncomes) {
        activeModel = mSet->mdlIncome;
        activeView = ui->tableIncomes;
    }
    else if (curW==ui->tabTransfer) {
        activeModel = mSet->mdlTransfer;
        activeView = ui->tableTransfer;
    }
    else if (curW==ui->tabUnknown) {
        activeModel = mSet->mdlUnknown;
        activeView = ui->tableUnknown;
    }
    // TODO other tabs
    else {
        activeModel = mSet->mdlTransfer;
        activeView = 0; //===>
    }
}

int PostImportDialog::mappedCurrentRow()
{
    if (!activeView)
        return -1;
    QModelIndexList proxySelection = activeView->selectionModel()->selectedRows();
    if (proxySelection.count()==0)
        return -1;
    QSortFilterProxyModel* selectedProxy = dynamic_cast<QSortFilterProxyModel*>(activeView->model());
    if (!selectedProxy)
        return -1;
    QModelIndex firstSelected = selectedProxy->mapToSource(proxySelection.first());
    return firstSelected.row();
}

void PostImportDialog::setOkAccessibility()
{
    ui->buttonBox->button(QDialogButtonBox::Ok)->setEnabled(mSet->canImport());
}

void PostImportDialog::on_actExpCandState_triggered()
{
    checkActiveTab();
    int r = mappedCurrentRow();
    if (r<0)
        return;
    ImpRecCandidate* c = activeModel->cand(r);
    QString s = tr("Row %1: source line %2\%3\nState: %4")
            .arg(r).arg(c->lineNumber).arg(c->source)
            .arg(c->stateString[c->state]);
    if (c->state==ImpRecCandidate::AmbiguousSubCategory)
        s += "\n\n" + tr("Category candidates:") + "\n" + c->ambigCategoriesCandidates(*db).join("\n");
    QMessageBox::information(0, S_INFORM, s);
}

void PostImportDialog::on_btnAddAlias_clicked()
{
    // Select alias type
    HwDatabase::AliasType alType;
    QString alS, alHint = "";
    checkActiveTab();
    int r = mappedCurrentRow();
    if (r<0)
        return;
    ImpRecCandidate* c = activeModel->cand(r);
    bool isIncome = c->type==ImpRecCandidate::Income;
    switch(c->state) {
    case ImpRecCandidate::UnknownAccount:
    {
        alType = HwDatabase::Account;
        bool unknownAkk =
            db->aliasId(c->accName, HwDatabase::Account)==-1
            && db->accountId(c->accName)==-1;
        alS = unknownAkk ? c->accName : c->accToName;
        break;
    }
    case ImpRecCandidate::UnknownCurrency:
        alType = HwDatabase::Currency;
        alS = c->currName;
        break;
    case ImpRecCandidate::UnknownUnit:
        alType = HwDatabase::Unit;
        alS = c->unitName;
        break;
    case ImpRecCandidate::UnknownCategory:
        alType = isIncome ? HwDatabase::IncomeCat
                          : HwDatabase::ExpenseCat;
        alS = c->catName;
        break;
    case ImpRecCandidate::UnknownSubCategory:
        alType = isIncome ? HwDatabase::IncomeSubCat
                          : HwDatabase::ExpenseSubCat;
        alS = c->subcatName;
        alHint = c->catName;
        break;
    case ImpRecCandidate::UnknownTransType:
        alType = HwDatabase::TransferType;
        alS = c->catName;
        break;
    case ImpRecCandidate::UnknownAlias:
        alType = isIncome ? HwDatabase::IncomeSubCat
                          : HwDatabase::ExpenseSubCat;
        alS = c->alias;
        break;
    default:
        QMessageBox::critical(0, S_ERROR,
            tr("No unknown aliases in this row"));
        return;
    }
    // Ask user
    AliasDialog* d = new AliasDialog(0, db);
    d->addAlias(alType, alS, alHint);
    delete d;
    // Update candidates and its view
    updateView();
}

void PostImportDialog::on_actAddAlias_triggered()
{
    on_btnAddAlias_clicked();
}

void PostImportDialog::on_actAddSubCategory_triggered()
{
    checkActiveTab();
    int r = mappedCurrentRow();
    ImpRecCandidate* c = activeModel->cand(r);
    bool isExpense = c->type==ImpRecCandidate::Expense;
    SubCategoryDialog* d = new SubCategoryDialog(isExpense, false, db, 0);
    QString scName = (!c->subcatName.isEmpty()) ? c->subcatName : c->alias;
    int res = d->addSubCategory(scName);
    delete d;
    // Update candidates and its view
    if (res>-1 || res==-2)
        updateView();
}

void PostImportDialog::on_actAddDefaultUnit_triggered()
{
    checkActiveTab();
    int r = mappedCurrentRow();
    if (r<0)
        return;
    ImpRecCandidate* c = activeModel->cand(r);
    if (c->subcatName.isEmpty()) {
        QMessageBox::critical(0, S_ERROR, S_ERR_NO_SUBCAT);
        return;
    }
    if (!c->unitName.isEmpty()) {
        QMessageBox::critical(0, S_ERROR, S_ERR_UNIT_ISNT_EMPTY);
        return;
    }
    if (c->type!=ImpRecCandidate::Income && c->type!=ImpRecCandidate::Expense) {
        QMessageBox::critical(0, S_ERROR, S_ERR_NOT_INC_NOT_EXP);
        return;
    }
    auto d = new AddDefaultUnitDialog(0, db);
    d->addDefaultUnit(c->idSubcat, c->subcatName, c->type==ImpRecCandidate::Expense);
    delete d;
    // Update candidates and its view
    updateView();
}

void PostImportDialog::on_btnQuickFilter_clicked()
{
    checkActiveTab();
    if (!activeView)
        return;
    QSortFilterProxyModel* proxy = dynamic_cast<QSortFilterProxyModel*>(activeView->model());
    if (!proxy)
        return;
    QString filterText = ui->leQuickFilter->text();
    if (filterText.isEmpty())
        proxy->setFilterWildcard("");
    else
        proxy->setFilterWildcard(filterText);
}

void PostImportDialog::on_actFilter_triggered()
{
    ui->leQuickFilter->setFocus();
}

void PostImportDialog::on_actResolveAmbiguity_triggered()
{
    checkActiveTab();
    int r = mappedCurrentRow();
    if (r<0)
        return;
    ImpRecCandidate* c = activeModel->cand(r);
    if (c->type!=ImpRecCandidate::Income && c->type!=ImpRecCandidate::Expense) {
        QMessageBox::critical(0, S_ERROR, S_ERR_NOT_INC_NOT_EXP);
        return;
    }
    if (c->state!=ImpRecCandidate::AmbiguousSubCategory) {
        QMessageBox::critical(0, S_ERROR, tr("No ambiguous subcategory at this record"));
        return;
    }
    bool ok;
    QString cat = QInputDialog::getItem(0, tr("Select category"), "",
        c->ambigCategoriesCandidates(*db), 0, false, &ok);
    if (ok) {
        c->catName = cat;
        c->subcatName = c->alias;
        updateView();
    }
}

void PostImportDialog::on_actShowDups_triggered()
{
    checkActiveTab();
    int r = mappedCurrentRow();
    if (r<0)
        return;
    ImpRecCandidate* c = activeModel->cand(r);
    DupFinder finder = intFile->searchDupsForOneCandidate(*db, *c, gd_defaultAmountDelta);
    if (finder.count()==0)
        return;
    HwDatabase::RevDictColl collImp;
    db->collectRevDict(collImp, "hw_imp_file", "filename");
    DupSet dupSet;
    finder.getResults(dupSet, c->catName, c->subcatName, collImp, true);
    QStringList dupStrings;
    for (const DupInfo& dup: dupSet.dups)
        dupStrings << QString("%1:%2:%3").arg(dup.sum).arg(dup.descr).arg(dup.src);
    QMessageBox::information(0, tr("Candidate duplicates"), dupStrings.join("\n"));
}

void PostImportDialog::on_cbShowOnlyProblematic_stateChanged(int)
{
    mSet->setShowOnlyProblematic(ui->cbShowOnlyProblematic->isChecked());
    mSet->updateModels();
}

void PostImportDialog::on_actConfirmDup_triggered()
{
    checkActiveTab();
    int r = mappedCurrentRow();
    if (r<0)
        return;
    ImpRecCandidate* c = activeModel->cand(r);
    intFile->candidates.removeOne(*c);
    updateView();
}


void PostImportDialog::on_actNotDup_triggered()
{
    checkActiveTab();
    int r = mappedCurrentRow();
    if (r<0)
        return;
    ImpRecCandidate* c = activeModel->cand(r);
    c->state = ImpRecCandidate::ReadyToImport;
    c->forceNotDup = true;
    updateView();
}


void PostImportDialog::on_btnOrganizer_clicked()
{
    CategoryOrganizerWindow* w = new CategoryOrganizerWindow(db, 0);
    w->setWindowModality(Qt::WindowModal); // else window will not responding
    w->show();
}

