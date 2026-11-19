/* Home Wallet
 *
 * Module: Duplicates search and collect data
 *
 * Copyright 2026 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#include "dupdata.h"
#include "genericdatabase.h"
#include "globals.h"

int DupVector::totalCount() const
{
    int res = 0;
    for (const DupSet& ds: *this)
        res += ds.dups.count();
    return res;
}

QString Duplicates::stat() const
{
    QString s = S_DK_EXPENSES + " %1/%2 "
                + S_DK_INCOMES  + " %3/%4 "
                + S_DK_TRANSFER + " %5/%6 "
        ;
    return s.arg(expenses.count()).arg(expenses.totalCount())
        .arg(incomes.count()).arg(incomes.totalCount())
        .arg(transfer.count()).arg(transfer.totalCount())
        ;
}

DupFinder::DupFinder(QSqlDatabase &db, const QDate &_d, int _sum)
    :d(_d), sum(_sum), qCandDup(db)
{}

void DupFinder::findDups(const QString& sqlDups, int idSubCat, int amountDelta)
{
    int sumMin = sum-amountDelta;
    int sumMax = sum+amountDelta;
    qCandDup.prepare(sqlDups);
    qCandDup.bindValue(":id_subcat", idSubCat);
    qCandDup.bindValue(":am_min", sumMin);
    qCandDup.bindValue(":am_max", sumMax);
    qCandDup.bindValue(":dc", d);
    qCandDup.bindValue(":dn", d.addDays(1));
    qCandDup.exec();
    qCandDup.first();
}

int DupFinder::count()
{
    if (qCandDup.isValid())
        return GenericDatabase::queryRecCount(qCandDup);
    else
        return 0;
}

void DupFinder::getResults(DupSet &dupSet, const QString &catName, const QString &subcatName, const HwDatabase::RevDictColl& collImp, bool showSrc)
{
    dupSet.d = d;
    dupSet.catName = catName;
    dupSet.subcatName = subcatName;
    qCandDup.first();
    while (qCandDup.isValid()) {
        DupInfo dup;
        dup.id = qCandDup.value(0).toInt();
        dup.sum = qCandDup.value(1).toInt();
        dup.descr = qCandDup.value(2).toString();
        if (showSrc) {
            int idImp = qCandDup.value(3).toInt();
            if (idImp>0)
                dup.src = collImp[idImp] + ":" + qCandDup.value(4).toString();
        }
        dupSet.dups <<dup;
        qCandDup.next();
    }
}
