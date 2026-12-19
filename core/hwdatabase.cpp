/* Home Wallet
 *
 * Module: Money application database wrapper
 *
 * Copyright 2024 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#include <QDir>
#include <QSqlError>
#include <QVariant>
//#include <iostream>

#include "globals.h"
#include "hwdatabase.h"
#include "pathmanager.h"

HwDatabase::HwDatabase()
    :GenericDatabase()
{
}

HwDatabase::~HwDatabase()
{
}

QString HwDatabase::fileName()
{
    return "homewallet.sqlite";
}

bool HwDatabase::getCounts(int &totalInCount, int &totalExpCount, int &totalTrCount, int &totalExchCount, int &totalLendCount, int &totalBorrowCount)
{
    bool ok = true; // Chained call
    totalInCount = execOneIntQuery("select count(id) from hw_in_op", &ok);
    totalExpCount = execOneIntQuery("select count(id) from hw_ex_op", &ok);
    totalTrCount = execOneIntQuery("select count(id) from hw_transfer", &ok);
    totalExchCount = execOneIntQuery("select count(id) from hw_curr_exch", &ok);
    totalLendCount = execOneIntQuery("select count(id) from hw_credit where is_lend=1", &ok);
    totalBorrowCount = execOneIntQuery("select count(id) from hw_credit where is_lend=0", &ok);
    return ok;
}

HwDatabase::DBFileState HwDatabase::test(const QString &dir)
{
    if (!open(dir))
        return OpenError;
    if (!checkTablePresence("hw_currency")) {
        close();
        return Alien;
    }
    // TODO if obsolete, must post reason in _lastError
    close();
    return Actual;
}

bool HwDatabase::upgrade(const QString &dir)
{
    // TODO
    return true;
}

bool HwDatabase::create(const QString &dir)
{
    // Open empty database
    if (!open(dir))
        return false;
    // Load SQL files
    if (!loadSqlFile(pathManager.dbCreateScriptPath()+QDir::separator()+"dbinit.sql"))
        return false;
    /*
    if (!loadSqlFile(pathManager.dbCreateScriptPath()+QDir::separator()+"loadcurrency.sql"))
        return false;
    */
    // Close before reopen
    close();
    return true;
}

bool HwDatabase::isEmpty()
{
    if (!isTableEmpty("hw_account"))
        return false;
    if (!isTableEmpty("hw_in_cat"))
        return false;
    if (!isTableEmpty("hw_ex_cat"))
        return false;
    if (!isTableEmpty("hw_transfer_type"))
        return false;
    // TODO other categories / currencies / non-account data
    return true;
}

int HwDatabase::addImportFile(const QString &fileName, const QString &fileType)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
        "insert into hw_imp_file (imp_date, filename, filetype) values (:imp_date, :filename, :filetype)"))
        return -1;
    sqlIns.bindValue(":imp_date", QDateTime::currentDateTime());
    sqlIns.bindValue(":filename", fileName);
    sqlIns.bindValue(":filetype", fileType);
    if (!execQuery(sqlIns)) {
        return -1;
    }
    return findImportFile(fileName);
}

int HwDatabase::findImportFile(const QString &fileName)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select id from hw_imp_file where filename=:filename"))
        return -1;
    sqlSel.bindValue(":filename", fileName);
    return dictId(sqlSel);
}

bool HwDatabase::addAlias(const QString &pattern, const QString &toDescr,
    AliasType aType, int idSrc)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
            "insert into hw_alias" \
            " (pattern, to_descr, id_ac, id_cur, id_un, id_icat, id_ecat, id_isubcat, id_esubcat, id_tt)" \
            " values" \
            " (:pattern, :to_descr, :id_ac, :id_cur, :id_un, :id_icat, :id_ecat, :id_isubcat, :id_esubcat, :id_tt)"))
            return -1;
    sqlIns.bindValue(":pattern", pattern);
    sqlIns.bindValue(":to_descr", toDescr);
    sqlIns.bindValue(":id_ac", idOrNull(idSrc, aType==Account));
    sqlIns.bindValue(":id_cur", idOrNull(idSrc, aType==Currency));
    sqlIns.bindValue(":id_un", idOrNull(idSrc, aType==Unit));
    sqlIns.bindValue(":id_icat", idOrNull(idSrc, aType==IncomeCat));
    sqlIns.bindValue(":id_ecat", idOrNull(idSrc, aType==ExpenseCat));
    sqlIns.bindValue(":id_isubcat", idOrNull(idSrc, aType==IncomeSubCat));
    sqlIns.bindValue(":id_esubcat", idOrNull(idSrc, aType==ExpenseSubCat));
    sqlIns.bindValue(":id_tt", idOrNull(idSrc, aType==TransferType));
    return execQuery(sqlIns);
}

int HwDatabase::aliasId(const QString &pattern, AliasType alType)
{
    QString sType;
    switch (alType) {
    case Account:
        sType = " and id_ac is not null";
        break;
    case Currency:
        sType = " and id_cur is not null";
        break;
    case Unit:
        sType = " and id_un is not null";
        break;
    case IncomeCat:
        sType = " and id_icat is not null";
        break;
    case IncomeSubCat:
        sType = " and id_isubcat is not null";
        break;
    case ExpenseCat:
        sType = " and id_ecat is not null";
        break;
    case ExpenseSubCat:
        sType = " and id_esubcat is not null";
        break;
    case TransferType:
        sType = " and id_tt is not null";
        break;
    default: // Any
        sType = "";
        break;
    }
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel,
          QString("select id from hw_alias where upper(pattern)=:pattern %1").arg(sType)))
            return -1;
        sqlSel.bindValue(":pattern", pattern.toUpper());
    }
    else {
        if (!prepQuery(sqlSel,
          QString("select id from hw_alias where pattern=:pattern %1").arg(sType)))
            return -1;
        sqlSel.bindValue(":pattern", pattern);
    }
    return dictId(sqlSel);
}

bool HwDatabase::collectAliasDescr(StrColl &coll, const QString &valuableFieldName)
{
    QSqlQuery sqlColl(sqlDb);
    if (!prepQuery(sqlColl, QString("select pattern, to_descr from hw_alias where %1 is not null order by pattern;")
          .arg(valuableFieldName)))
        return false;
    if (!execQuery(sqlColl))
        return false;
    sqlColl.first();
    while (sqlColl.isValid()) {
        coll[sqlColl.value(0).toString()] = sqlColl.value(1).toString();
        sqlColl.next();
    }
    return true;
}

int HwDatabase::addAccount(const QString &name, const QString &descr,
    const QDateTime& foundation, const MultiCurrById& startBalance)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_account (name, descr, foundation) values (:name, :descr, :foundation)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":descr", descr);
    sqlIns.bindValue(":foundation", dateOrNull(foundation));    
    if (!execQuery(sqlIns))
        return -1;
    int idAcc = accountId(name, Qt::CaseSensitive);
    // CaseSensitive because in HB it's different records
    // Insert start balance
    for (int idCur: startBalance.keys()) {
        if (!prepQuery(sqlIns,
            "insert into hw_acc_init(id_ac, id_cur, init_sum) values (:id_ac, :id_cur, :init_sum)"))
            return -1;
        sqlIns.bindValue(":id_ac", idAcc);
        sqlIns.bindValue(":id_cur", idCur);
        sqlIns.bindValue(":init_sum", startBalance[idCur]);
        if (!execQuery(sqlIns))
            return -1;
    }
    return idAcc;
}

int HwDatabase::accountId(const QString &name, Qt::CaseSensitivity cs)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported && cs==Qt::CaseInsensitive) {
        if (!prepQuery(sqlSel, "select id from hw_account where upper(name)=:name"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel, "select id from hw_account where name=:name"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    return dictId(sqlSel);
}

QString HwDatabase::accountById(int idAcc)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select name from hw_account where id=:id"))
        return "";
    sqlSel.bindValue(":id", idAcc);
    return dictName(sqlSel);
}

int HwDatabase::addUnit(const QString &name, const QString &shortName, const QString &descr)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns, "insert into hw_unit (name, short_name, descr) values (:name, :short_name, :descr)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":short_name", shortName);
    sqlIns.bindValue(":descr", descr);
    if (!execQuery(sqlIns))
        return -1;
    return unitId(name);
}

bool HwDatabase::deleteAccount(int idAcc)
{
    if (!checkForMultiEmpty(idAcc, QStringList()
        << "select count(id) from hw_in_op where id_ac=:id"
        << "select count(id) from hw_ex_op where id_ac=:id"
        << "select count(id) from hw_receipt where id_ac=:id"
        << "select count(id) from hw_transfer where id_ac_out=:id or id_ac_in=:id"
        << "select count(id) from hw_curr_exch where id_ac=:id"
        << "select count(id) from hw_credit where id_ac=:id"
        << "select count(id) from hw_repayment where id_ac=:id"
                            ))
        return false;
    QSqlQuery qCh(sqlDb), qD(sqlDb);
    // Remove inits and history cycle
    if (!prepQuery(qCh, "select id from hw_acc_init where id_ac=:id_ac"))
        return false;
    qCh.bindValue(":id_ac", idAcc);
    if (!execQuery(qCh))
        return false;
    qCh.first();
    while (qCh.isValid()) {
        int idAccInit = qCh.value(0).toInt();
        if (!execSimpleQuery(QString("delete from hw_acc_hist where id_ai=%1").arg(idAccInit)))
            return false;
        qCh.next();
    }
    if (!execSimpleQuery(QString("delete from hw_acc_init where id_ac=%1").arg(idAcc)))
        return false;
    // Remove aliases
    if (!execSimpleQuery(QString("delete from hw_alias where id_ac=%1").arg(idAcc)))
        return false;
    // Remove account
    return execSimpleQuery(QString("delete from hw_account where id=%1").arg(idAcc));
}

int HwDatabase::unitId(const QString &name)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel, "select id from hw_unit where upper(short_name)=:name"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel, "select id from hw_unit where short_name=:name"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    int res = dictId(sqlSel);
    if (res==-1) {
        if (!prepQuery(sqlSel, "select id from hw_unit where name=:name"))
            return -1;
        sqlSel.bindValue(":name", name);
        res = dictId(sqlSel);

    }
    return res;
}

QString HwDatabase::unitById(int idUnit)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select short_name from hw_unit where id=:id"))
        return "";
    sqlSel.bindValue(":id", idUnit);
    return dictName(sqlSel);
}

int HwDatabase::currencyIdByAbbr(const QString &abbr)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select id from hw_currency where abbr=:abbr"))
        return -1;
    sqlSel.bindValue(":abbr", abbr);
    return dictId(sqlSel);
}

int HwDatabase::defaultCurrencyId()
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select id from hw_currency where is_main=1"))
        return -1;
    int id = dictId(sqlSel);
    if (id==-1 && _lastError.isEmpty())
        _lastError = S_ERR_MAIN_CURR_MISSING;
    return id;
}

bool HwDatabase::collectCurrencyRateDirections(CurrRateDirections &rateDirections)
{
    QSqlQuery sqlColl(sqlDb);
    if (!prepQuery(sqlColl, "select id, is_unit from hw_currency order by seq_order;"))
        return false;
    if (!execQuery(sqlColl))
        return false;
    sqlColl.first();
    while (sqlColl.isValid()) {
        rateDirections[sqlColl.value(0).toInt()] = sqlColl.value(1).toInt();
        sqlColl.next();
    }
    return true;
}

int HwDatabase::addCurrencyRateSession(const QDateTime &chDT)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_curr_rate_session(ch_date) " \
      "values (:ch_date)"))
        return 0;
    sqlIns.bindValue(":ch_date", chDT);
    return execQuery(sqlIns) ? getLastSequenceValue("hw_curr_rate_session") : -1;
}

bool HwDatabase::addCurrencyRate(int idSes, int idCur, int idCurDefault,
    const CurrRateDirections &rateDirections, double rate)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_curr_rate(id_css, id_cur_unit, id_cur_rated, rate) " \
      "values (:id_css, :id_cur_unit, :id_cur_rated, :rate)"))
        return 0;
    sqlIns.bindValue(":id_css", idSes);
    if (rateDirections[idCur]==1) {
        sqlIns.bindValue(":id_cur_unit", idCur);
        sqlIns.bindValue(":id_cur_rated", idCurDefault);
    }
    else {
        sqlIns.bindValue(":id_cur_unit", idCurDefault);
        sqlIns.bindValue(":id_cur_rated", idCur);
    }
    sqlIns.bindValue(":rate", rate);
    return execQuery(sqlIns);
}

int HwDatabase::addIncomeCategory(const QString &name, const QString &descr)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns, "insert into hw_in_cat (name, descr) values (:name, :descr)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":descr", descr);
    if (!execQuery(sqlIns))
        return -1;
    int idCat = incomeCategoryId(name);
    // Insert empty subcategory
    if (!prepQuery(sqlIns,
      "insert into hw_in_subcat (id_icat, name, descr) values (:id_icat, :name, :descr)"))
        return -1;
    sqlIns.bindValue(":name", "--");
    sqlIns.bindValue(":descr", QObject::tr("No subcategory"));
    sqlIns.bindValue(":id_icat", idCat);
    return execQuery(sqlIns) ? idCat : -1;
}

int HwDatabase::incomeCategoryId(const QString &name)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel, "select id from hw_in_cat where upper(name)=:name"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel, "select id from hw_in_cat where name=:name"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    return dictId(sqlSel);
}

QString HwDatabase::incomeCategoryById(int idCat)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select name from hw_in_cat where id=:id"))
        return "";
    sqlSel.bindValue(":id", idCat);
    return dictName(sqlSel);
}

bool HwDatabase::deleteIncomeCategory(int idCat)
{
    return deleteRecIfEmpty(idCat,
        "select count(id) from hw_in_subcat where id_icat=:id",
        "delete from hw_alias where id_icat=:id",
        "delete from hw_in_cat where id=:id");
}

int HwDatabase::addIncomeSubCategory(int idParentCat, const QString &name, const QString &descr, int idDefUnit)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_in_subcat (id_icat, name, descr, id_un_default) values (:id_icat, :name, :descr, :id_un_default)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":descr", descr);
    sqlIns.bindValue(":id_icat", idParentCat);
    sqlIns.bindValue(":id_un_default", idOrNull(idDefUnit));
    if (!execQuery(sqlIns))
        return -1;
    else
        return incomeSubCategoryId(idParentCat, name);
}

int HwDatabase::incomeSubCategoryId(int idParentCat, const QString &name)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel,
          "select id from hw_in_subcat where upper(name)=:name and id_icat=:id_icat"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel,
          "select id from hw_in_subcat where name=:name and id_icat=:id_icat"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    sqlSel.bindValue(":id_icat", idParentCat);
    return dictId(sqlSel);
}

QString HwDatabase::incomeSubCategoryById(int idSubCat)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select name from hw_in_subcat where id=:id"))
        return "";
    sqlSel.bindValue(":id", idSubCat);
    return dictName(sqlSel);
}

bool HwDatabase::editIncomeSubCategory(int idSubCat, const QString &name, const QString &descr, int idDefUnit)
{
    QSqlQuery sqlUpd(sqlDb);
    if (!prepQuery(sqlUpd,
                   "update hw_in_subcat set name=:name, descr=:descr, id_un_default=:id_un_default where id=:id"))
        return false;
    sqlUpd.bindValue(":id", idSubCat);
    sqlUpd.bindValue(":name", name);
    sqlUpd.bindValue(":descr", descr);
    sqlUpd.bindValue(":id_un_default", idOrNull(idDefUnit));
    return execQuery(sqlUpd);
}

bool HwDatabase::deleteIncomeSubcategory(int idSubCat)
{
    return deleteRecIfEmpty(idSubCat,
        "select count(id) from hw_in_op where id_isubcat=:id",
        "delete from hw_alias where id_isubcat=:id",
        "delete from hw_in_subcat where id=:id");
}

int HwDatabase::addExpenseCategory(const QString &name, const QString &descr)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_ex_cat (name, descr) values (:name, :descr)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":descr", descr);
    if (!execQuery(sqlIns))
        return -1;
    int idCat = expenseCategoryId(name);
    // Insert empty subcategory
    if (!prepQuery(sqlIns,
      "insert into hw_ex_subcat (id_ecat, name, descr) values (:id_ecat, :name, :descr)"))
        return -1;
    sqlIns.bindValue(":name", "--");
    sqlIns.bindValue(":descr", QObject::tr("No subcategory"));
    sqlIns.bindValue(":id_ecat", idCat);
    return execQuery(sqlIns) ? idCat : -1;
}

int HwDatabase::expenseCategoryId(const QString &name)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel, "select id from hw_ex_cat where upper(name)=:name"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel, "select id from hw_ex_cat where name=:name"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    return dictId(sqlSel);
}

QString HwDatabase::expenseCategoryById(int idCat)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select name from hw_ex_cat where id=:id"))
        return "";
    sqlSel.bindValue(":id", idCat);
    return dictName(sqlSel);
}

bool HwDatabase::deleteExpenseCategory(int idCat)
{
    return deleteRecIfEmpty(idCat,
        "select count(id) from hw_ex_subcat where id_ecat=:id",
        "delete from hw_alias where id_ecat=:id",
        "delete from hw_ex_cat where id=:id");
}

int HwDatabase::addExpenseSubCategory(int idParentCat, const QString &name, const QString &descr, int idDefUnit)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_ex_subcat (id_ecat, name, descr, id_un_default) values (:id_ecat, :name, :descr, :id_un_default)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":descr", descr);
    sqlIns.bindValue(":id_ecat", idParentCat);
    sqlIns.bindValue(":id_un_default", idOrNull(idDefUnit));
    if (!execQuery(sqlIns))
        return -1;
    else
        return expenseSubCategoryId(idParentCat, name);
}

int HwDatabase::expenseSubCategoryId(int idParentCat, const QString &name)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel,
          "select id from hw_ex_subcat where upper(name)=:name and id_ecat=:id_ecat"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel,
          "select id from hw_ex_subcat where name=:name and id_ecat=:id_ecat"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    sqlSel.bindValue(":id_ecat", idParentCat);
    return dictId(sqlSel);
}

QString HwDatabase::expenseSubCategoryById(int idSubCat)
{
    QSqlQuery sqlSel(sqlDb);
    if (!prepQuery(sqlSel, "select name from hw_ex_subcat where id=:id"))
        return "";
    sqlSel.bindValue(":id", idSubCat);
    return dictName(sqlSel);
}

bool HwDatabase::editExpenseSubCategory(int idSubCat, const QString &name, const QString &descr, int idDefUnit)
{
    QSqlQuery sqlUpd(sqlDb);
    if (!prepQuery(sqlUpd,
        "update hw_ex_subcat set name=:name, descr=:descr, id_un_default=:id_un_default where id=:id"))
        return false;
    sqlUpd.bindValue(":id", idSubCat);
    sqlUpd.bindValue(":name", name);
    sqlUpd.bindValue(":descr", descr);
    sqlUpd.bindValue(":id_un_default", idOrNull(idDefUnit));
    return execQuery(sqlUpd);
}

bool HwDatabase::deleteExpenseSubCategory(int idSubCat)
{
    return deleteRecIfEmpty(idSubCat,
        "select count(id) from hw_ex_op where id_esubcat=:id",
        "delete from hw_alias where id_esubcat=:id",
        "delete from hw_ex_subcat where id=:id");
}

int HwDatabase::addTransferType(const QString &name, const QString &descr)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_transfer_type (name, descr) values (:name, :descr)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":descr", descr);
    if (!execQuery(sqlIns))
        return -1;
    else
        return transferTypeId(name);
}

int HwDatabase::transferTypeId(const QString &name)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel,
          "select id from hw_transfer_type where upper(name)=:name"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel,
          "select id from hw_transfer_type where name=:name"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    return dictId(sqlSel);
}

bool HwDatabase::deleteTransferType(int idTT)
{
    return deleteRecIfEmpty(idTT,
        "select count(id) from hw_transfer where id_tt=:id",
        "delete from hw_alias where id_tt=:id",
        "delete from hw_transfer_type where id=:id");
}

int HwDatabase::addCorrespondent(const QString &name, const QString &descr)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_correspondent (name, descr) values (:name, :descr)"))
        return -1;
    sqlIns.bindValue(":name", name);
    sqlIns.bindValue(":descr", descr);
    if (!execQuery(sqlIns))
        return -1;
    else
        return correspondentId(name);
}

int HwDatabase::correspondentId(const QString &name)
{
    QSqlQuery sqlSel(sqlDb);
    if (isICUSupported) {
        if (!prepQuery(sqlSel,
          "select id from hw_correspondent where upper(name)=:name"))
            return -1;
        sqlSel.bindValue(":name", name.toUpper());
    }
    else {
        if (!prepQuery(sqlSel,
          "select id from hw_hw_correspondent where name=:name"))
            return -1;
        sqlSel.bindValue(":name", name);
    }
    return dictId(sqlSel);
}

bool HwDatabase::addIncomeOp(const QDateTime &opDT, double quantity, int amount, int idAcc, int idCur, int idSubCat, int idUnit,
     bool attention, const QString &descr,
     int idImp, const QString& uid, const QString& impSource)
{
    QSqlQuery sqlIns(sqlDb);
     if (!prepQuery(sqlIns,
      "insert into hw_in_op(op_date, quantity, amount, id_ac, id_cur, id_isubcat, id_un, attention, descr, id_imp, uid_imp, imp_source) " \
      "values (:op_date, :quantity, :amount, :id_ac, :id_cur, :id_isubcat, :id_un, :attention, :descr, :id_imp, :uid_imp, :imp_source)"))
         return -1;
    sqlIns.bindValue(":op_date", opDT);
    sqlIns.bindValue(":quantity", quantity);
    sqlIns.bindValue(":amount", amount);
    sqlIns.bindValue(":id_ac", idAcc);
    sqlIns.bindValue(":id_cur", idCur);
    sqlIns.bindValue(":id_isubcat", idSubCat);
    sqlIns.bindValue(":id_un", idOrNull(idUnit));
    sqlIns.bindValue(":attention", attention);
    sqlIns.bindValue(":descr", strOrNull(descr));
    sqlIns.bindValue(":id_imp", idOrNull(idImp));
    sqlIns.bindValue(":uid_imp", strOrNull(uid));
    sqlIns.bindValue(":imp_source", strOrNull(impSource));
    return execQuery(sqlIns);
}

bool HwDatabase::addExpenseOp(const QDateTime &opDT, double quantity, int amount,
    int idAcc, int idCur, int idSubCat, int idUnit,
    int idReceipt, int discount, bool attention, const QString &descr,
    int idImp, const QString& uid, const QString& impSource)
{
    QSqlQuery sqlIns(sqlDb);
         if (!prepQuery(sqlIns,
          "insert into hw_ex_op(op_date, quantity, amount, id_ac, id_cur, id_esubcat, id_un, id_rc, discount, attention, descr, id_imp, uid_imp, imp_source) " \
          "values (:op_date, :quantity, :amount, :id_ac, :id_cur, :id_esubcat, :id_un, :id_rc, :discount, :attention, :descr, :id_imp, :uid_imp, :imp_source)"))
             return -1;
    sqlIns.bindValue(":op_date", opDT);
    sqlIns.bindValue(":quantity", quantity);
    sqlIns.bindValue(":amount", amount);
    sqlIns.bindValue(":id_ac", idAcc);
    sqlIns.bindValue(":id_cur", idCur);
    sqlIns.bindValue(":id_esubcat", idSubCat);
    sqlIns.bindValue(":id_un", idOrNull(idUnit));
    sqlIns.bindValue(":id_rc", idOrNull(idReceipt));
    sqlIns.bindValue(":discount", intOrNull(discount, discount!=0));
    sqlIns.bindValue(":attention", attention);
    sqlIns.bindValue(":descr", strOrNull(descr));
    sqlIns.bindValue(":id_imp", idOrNull(idImp));
    sqlIns.bindValue(":uid_imp", strOrNull(uid));
    sqlIns.bindValue(":imp_source", strOrNull(impSource));
    return execQuery(sqlIns);
}

bool HwDatabase::addTransfer(const QDateTime &opDT, int amount, int idCur, int idAccFrom, int idAccTo,
    int idTransferType, const QString &descr,
    int idImp, const QString &uid, const QString& impSource)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_transfer(op_date, amount, id_cur, id_ac_out, id_ac_in, id_tt, descr, id_imp, uid_imp, :imp_source) " \
      "values (:op_date, :amount, :id_cur, :id_ac_out, :id_ac_in, :id_tt, :descr, :id_imp, :uid_imp, :imp_source)"))
        return -1;
    sqlIns.bindValue(":op_date", opDT);
    sqlIns.bindValue(":amount", amount);
    sqlIns.bindValue(":id_cur", idCur);
    sqlIns.bindValue(":id_ac_out", idAccFrom);
    sqlIns.bindValue(":id_ac_in", idAccTo);
    sqlIns.bindValue(":id_tt", idTransferType);
    sqlIns.bindValue(":descr", strOrNull(descr));
    sqlIns.bindValue(":id_imp", idOrNull(idImp));
    sqlIns.bindValue(":uid_imp", strOrNull(uid));
    sqlIns.bindValue(":imp_source", strOrNull(impSource));
    return execQuery(sqlIns);
}

bool HwDatabase::addCurrencyConv(const QDateTime &opDT, int idAcc,
    int idCurFrom, int amountFrom,
    int idCurTo, int amountTo, const QString &descr,
    int idImp, const QString &uid, const QString& impSource)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_curr_exch(op_date, id_ac, id_cur_in, id_cur_out, amount_in, amount_out, descr, id_imp, uid_imp, imp_source) " \
      "values (:op_date, :id_ac, :id_cur_in, :id_cur_out, :amount_in, :amount_out, :descr, :id_imp, :uid_imp, :imp_source)"))
        return -1;
    sqlIns.bindValue(":op_date", opDT);
    sqlIns.bindValue(":id_ac", idAcc);
    sqlIns.bindValue(":id_cur_out", idCurFrom);
    sqlIns.bindValue(":id_cur_in", idCurTo);
    sqlIns.bindValue(":amount_out", amountFrom);
    sqlIns.bindValue(":amount_in", amountTo);
    sqlIns.bindValue(":descr", strOrNull(descr));
    sqlIns.bindValue(":id_imp", idOrNull(idImp));
    sqlIns.bindValue(":uid_imp", strOrNull(uid));
    sqlIns.bindValue(":imp_source", strOrNull(impSource));
    return execQuery(sqlIns);
}

bool HwDatabase::addCredit(const QDateTime &opDT, const QDateTime &closeDT, const QDateTime &remindDT,
    bool isLend, int idCrs,
    int amount, int downPay, int moneyBack, int moneyRemainingDebt,
    int idAcc, int idCur, double rate, bool isRateOneTime,
    int period, int periodUnit,
    bool isClosed, const QString &descr,
    int idImp, const QString &uid, const QString& impSource)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_credit(" \
      " op_date, close_date, remind_date, is_lend, id_crs," \
      " amount, down_pay, money_back, money_remaining_debt, id_ac, id_cur," \
      " rate, is_rate_onetime, period, period_unit, is_closed, descr," \
      " id_imp, uid_imp, imp_source" \
      ") values (" \
      " :op_date, :close_date, :remind_date, :is_lend, :id_crs," \
      " :amount, :down_pay, :money_back, :money_remaining_debt, :id_ac, :id_cur," \
      " :rate, :is_rate_onetime, :period, :period_unit, :is_closed, :descr," \
      " :id_imp, :uid_imp, :imp_source)"))
        return false;
    sqlIns.bindValue(":op_date", opDT);
    sqlIns.bindValue(":close_date", dateOrNull(closeDT));
    sqlIns.bindValue(":remind_date", dateOrNull(remindDT));
    sqlIns.bindValue(":is_lend", isLend);
    sqlIns.bindValue(":id_crs", idCrs);
    sqlIns.bindValue(":amount", amount);
    sqlIns.bindValue(":down_pay", intOrNull(downPay, downPay!=0));
    sqlIns.bindValue(":money_back", moneyBack);
    sqlIns.bindValue(":money_remaining_debt", moneyRemainingDebt); // New
    sqlIns.bindValue(":id_ac", idAcc);
    sqlIns.bindValue(":id_cur", idCur);
    sqlIns.bindValue(":rate", intOrNull(rate, rate!=0));
    sqlIns.bindValue(":is_rate_onetime", isRateOneTime);
    sqlIns.bindValue(":period", intOrNull(period, period!=0));
    sqlIns.bindValue(":period_unit", periodUnit);
    sqlIns.bindValue(":is_closed", isClosed);
    sqlIns.bindValue(":descr", strOrNull(descr));
    sqlIns.bindValue(":id_imp", idOrNull(idImp));
    sqlIns.bindValue(":uid_imp", strOrNull(uid));
    sqlIns.bindValue(":imp_source", strOrNull(impSource));
    return execQuery(sqlIns);
}

bool HwDatabase::addRepayment(int idCrd, const QDateTime &opDT, int amount, int idAcc, int idCur, const QString &descr,
    int idImp, const QString &uid, const QString& impSource)
{
    QSqlQuery sqlIns(sqlDb);
    if (!prepQuery(sqlIns,
      "insert into hw_repayment(" \
      " id_crd, op_date, amount, id_ac, id_cur, descr," \
      " id_imp, uid_imp, imp_source" \
      ") values (" \
      " :id_crd, :op_date, :amount, :id_ac, :id_cur, :descr," \
      " :id_imp, :uid_imp, :imp_source)"))
        return false;
    sqlIns.bindValue(":id_crd", idCrd);
    sqlIns.bindValue(":op_date", opDT);
    sqlIns.bindValue(":id_ac", idAcc);
    sqlIns.bindValue(":id_cur", idCur);
    sqlIns.bindValue(":amount", amount);
    sqlIns.bindValue(":descr", strOrNull(descr));
    sqlIns.bindValue(":id_imp", idOrNull(idImp));
    sqlIns.bindValue(":uid_imp", strOrNull(uid));
    sqlIns.bindValue(":imp_source", strOrNull(impSource));
    return execQuery(sqlIns);
}

bool HwDatabase::testDateRange(QDateTime &dtMin, QDateTime &dtMax)
{
    auto testTableDateRange = [this, &dtMin, &dtMax](const QString& tableName)->bool
    {
        QSqlQuery sqlTest(sqlDb);
        if (!prepQuery(sqlTest, QString("select op_date from %1 order by op_date").arg(tableName)))
            return false;
        if (!execQuery(sqlTest))
            return false;
        if (queryRecCount(sqlTest)==0)
            return true;
        sqlTest.first();
        QDateTime dt = sqlTest.value(0).toDateTime();
        if (dtMin.isNull())
            dtMin = dt;
        else if (dt<dtMin)
            dtMin = dt;
        sqlTest.last();
        dt = sqlTest.value(0).toDateTime();
        if (dtMax.isNull())
            dtMax = dt;
        else if (dt>dtMax)
            dtMax = dt;
        return true;
    };
    dtMin = dtMax = QDateTime();
    if (!testTableDateRange("hw_ex_op"))
        return false;
    if (!testTableDateRange("hw_in_op"))
        return false;
    if (!testTableDateRange("hw_transfer"))
        return false;
    if (!testTableDateRange("hw_curr_exch"))
        return false;
    if (!testTableDateRange("hw_credit"))
        return false;
    // TODO rates? need ch_date instead op_date
    if (dtMin.isNull() || dtMax.isNull()) {
        _lastError = S_EMPTY_DB;
        return false;
    }
    else
        return true;
}

