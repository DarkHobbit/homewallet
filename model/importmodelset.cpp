/* Home Wallet
 *
 * Module: Set of models for interactive import
 *
 * Copyright 2025 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#include "globals.h"
#include "importmodelset.h"

ImportModelSet::ImportModelSet(ImpCandidates *_cands, QObject *parent)
    :QObject(parent), cands(_cands)
{
    // Categorize all candidates
    //ibuildRefs();
    // Create models
    mdlIncome = new ImportCandidatesModel(ImpRecCandidate::Income, refsIncome, refsProbIncome, this);
    proxyIncome = makeProxy(mdlIncome);
    mdlExpense = new ImportCandidatesModel(ImpRecCandidate::Expense, refsExpense, refsProbExpense, this);
    proxyExpense = makeProxy(mdlExpense);
    mdlTransfer = new ImportCandidatesModel(ImpRecCandidate::Transfer, refsTransfer, refsProbTransfer, this);
    proxyTransfer = makeProxy(mdlTransfer);
    mdlDebAndCred = new ImportCandidatesModel(ImpRecCandidate::Debtor, refsDebAndCred, refsProbDebAndCred, this);
    proxyDebAndCred = makeProxy(mdlDebAndCred);
    mdlUnknown = new ImportCandidatesModel(ImpRecCandidate::Unknown, refsUnknown, refsUnknown, this);
    proxyUnknown = makeProxy(mdlUnknown);
}

void ImportModelSet::setShowOnlyProblematic(bool value)
{
    mdlIncome->setShowOnlyProblematic(value);
    mdlExpense->setShowOnlyProblematic(value);
    mdlTransfer->setShowOnlyProblematic(value);
    mdlDebAndCred->setShowOnlyProblematic(value);
    // mdlUnknown - not need
}

void ImportModelSet::buildRefs()
{
    refsIncome.clear();
    refsExpense.clear();
    refsTransfer.clear();
    refsDebAndCred.clear();
    refsUnknown.clear();
    refsProbIncome.clear();
    refsProbExpense.clear();
    refsProbTransfer.clear();
    refsProbDebAndCred.clear();
    // Categorize all candidates
    for (ImpRecCandidate& cand: *cands) {
        bool notReady = cand.state!=ImpRecCandidate::ReadyToImport;
        switch (cand.type) {
        case ImpRecCandidate::Income:
            refsIncome << &cand;
            if (notReady)
                refsProbIncome << &cand;
            break;
        case ImpRecCandidate::Expense:
        case ImpRecCandidate::ReceiptStart:
        case ImpRecCandidate::ReceiptEnd:
            refsExpense << &cand;
            if (notReady)
                refsProbExpense << &cand;
            break;
        case ImpRecCandidate::Transfer:
            refsTransfer << &cand;
            if (notReady)
                refsProbTransfer << &cand;
            break;
        case ImpRecCandidate::Debtor:
        case ImpRecCandidate::Creditor:
            refsDebAndCred << &cand;
            if (notReady)
                refsProbDebAndCred << &cand;
            break;
        default:
            refsUnknown << &cand;
        }
    }
}

QString ImportModelSet::stat()
{
    calcAllCounts();
    return tr("Candidates (all/ready): expenses %1/%2, incomes %3/%4, transfer %5/%6, debit-credit %7/%8, unknown %9")
            .arg(refsExpense.count()).arg(expReadyCount)
            .arg(refsIncome.count()).arg(incReadyCount)
            .arg(refsTransfer.count()).arg(trfReadyCount)
            .arg(refsDebAndCred.count()).arg(dncReadyCount)
            .arg(refsUnknown.count())
          + "\n"
          + tr("Possibly duplicates: expenses %1, incomes %2, transfer %3, debit-credit %4")
            .arg(expPossDupCount).arg(incPossDupCount)
            .arg(trfPossDupCount).arg(dncPossDupCount)
          + "\n"
            + tr("Ambiguous subcategories: expenses %1, incomes %2")
              .arg(expAmbigCount).arg(incAmbigCount);
}

bool ImportModelSet::canImport()
{
    calcAllCounts();
    return
        (refsExpense.count()==expReadyCount) &&
        (refsIncome.count()==incReadyCount) &&
        (refsTransfer.count()==trfReadyCount) &&
        (refsDebAndCred.count()==dncReadyCount) &&
            (refsUnknown.count()==0);
}

QSortFilterProxyModel *ImportModelSet::makeProxy(ImportCandidatesModel *source)
{
    QSortFilterProxyModel *proxy = new QSortFilterProxyModel(this);
    proxy->setSourceModel(source);
    proxy->setFilterKeyColumn(-1);
    proxy->setFilterCaseSensitivity(Qt::CaseInsensitive); // Driver == driver
    proxy->setSortRole(SortStringRole);
    return proxy;
}

void ImportModelSet::updateModels()
{
    buildRefs();
    mdlIncome->update();
    mdlExpense->update();
    mdlTransfer->update();
    mdlDebAndCred->update();
    mdlUnknown->update();
}

void ImportModelSet::calcCounts(CandRefs &refs, int &readyCount, int &possiblyDupsCount)
{
    readyCount = 0;
    possiblyDupsCount = 0;
    for (ImpRecCandidate* cand: refs) {
        if (cand->state==ImpRecCandidate::ReadyToImport || cand->state==ImpRecCandidate::PossiblyDup)
            readyCount++;
        if (cand->state==ImpRecCandidate::PossiblyDup)
            possiblyDupsCount++;
    }
}

void ImportModelSet::calcAmbigCount(CandRefs &refs, int& ambigCount)
{
    ambigCount = 0;
    for (ImpRecCandidate* cand: refs) {
        if (cand->state==ImpRecCandidate::AmbiguousSubCategory)
            ambigCount++;
    }
}

void ImportModelSet::calcAllCounts()
{
    calcCounts(refsIncome, incReadyCount, incPossDupCount);
    calcAmbigCount(refsIncome, incAmbigCount);
    calcCounts(refsExpense, expReadyCount, expPossDupCount);
    calcAmbigCount(refsExpense, expAmbigCount);
    calcCounts(refsTransfer, trfReadyCount, trfPossDupCount);
    calcCounts(refsDebAndCred, dncReadyCount, dncPossDupCount);
}
