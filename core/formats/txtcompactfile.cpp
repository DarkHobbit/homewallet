/* Home wallet
 *
 * Module: Compact Text File (see ???) export/import
 *
 * Copyright 2025 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. See COPYING file for more details.
 *
 */

#include <QRegExp>
#include <QTextStream>
#include "txtcompactfile.h"

#define S_ERR_FIRST_DATE \
QObject::tr("First non-empty string in file must be full (yyMMdd) date.\nFound: %1")


TxtCompactFile::TxtCompactFile() {}

QStringList TxtCompactFile::supportedExtensions()
{
    return (QStringList() << "txt" << "TXT");
}

QStringList TxtCompactFile::supportedFilters()
{
    return (QStringList() << QObject::tr("Compact text file (*.txt *.TXT)"));
}

QIODevice::OpenMode TxtCompactFile::supportedModes()
{
    return QIODevice::ReadOnly;
}

FileFormat::SubTypeFlags TxtCompactFile::supportedExportSubTypes()
{
    return Unknown;
}

bool TxtCompactFile::detect(const QString &path)
{
    if (!openFile(path, QIODevice::ReadOnly))
        return false;    
    QTextStream ss(&file);
    QString s;
    do {
        s = ss.readLine().trimmed();
    } while (!ss.atEnd() && s.isEmpty());
    bool res = s.startsWith(":") && s.endsWith(":");
    closeFile();
    return res;
}

QString TxtCompactFile::formatAbbr()
{
    return "TXTCF";
}

#include <iostream>
bool TxtCompactFile::importRecords(const QString &path, HwDatabase &db)
{
    if (!openFile(path, QIODevice::ReadOnly))
        return false;
    candidates.clear();
    QTextStream ss(&file);
    QString s;
    QDate lastDate;
    QRegExp reFullDate(":(\\d\\d\\d\\d\\d\\d):");

    QRegExp reOnlyDay(":(\\d\\d?):");
    // Тип, СумЦел, СумДроб, Источ, Кат+Подкат,  КолЦел, КолДроб, Хвост
    QRegExp reIncExp("(\\+?)(\\d+)(?:,|\\.?)(\\d*)(\\:[^@\\:\\s]+)?(@[^@\\s]+)?(?:\\s+)(\\D+)(?:\\s+)(-?\\d*[.,]?\\d*)(\\S+)?(?:\\s+)?(.*)?");
    // СумЦел, СумДроб, Источ, >> Приём, Хвост
    QRegExp reTransfer("(\\d+)(?:,|\\.?)(\\d*)(\\:[^@\\:\\s]+)?(@[^@\\s]+)(?:\\s+)>>(?:\\s+)(@[^@\\s]+) (.*)?");
    int line = 0;
    do {
        line++;
        s = ss.readLine().trimmed();
        if (s.isEmpty() || s.startsWith("#"))
            continue;
        // Date for some next lines
        if (reFullDate.exactMatch(s)) {
            lastDate = QDate::fromString(QString("20")+reFullDate.cap(1), "yyyyMMdd");
            // TODO m.b. separately add reVeryFullData for :19691228: records
            if (!lastDate.isValid()) {
                _fatalError = QObject::tr("Invalid date: %1").arg(s);
                closeFile();
                return false;
            }
            continue;
        }
        else if (reOnlyDay.exactMatch(s)) {
            if (lastDate.isNull()) {
                _fatalError = S_ERR_FIRST_DATE.arg(s);
                closeFile();
                return false;
            }
            lastDate = QDate(lastDate.year(), lastDate.month(), reOnlyDay.cap(1).toInt());
            if (!lastDate.isValid()) {
                _fatalError = QObject::tr("Invalid day for this month: %1, last date was %2")
                    .arg(reOnlyDay.cap(1)).arg(lastDate.toString());
                closeFile();
                return false;
            }
            continue;
        }
        else

        // Before money lines, at least one FULL date must be
        if (lastDate.isNull()) {
            _fatalError = S_ERR_FIRST_DATE.arg(s);
            closeFile();
            return false;
        }
#if QT_VERSION < QT_VERSION_CHECK(5, 14, 0)
        QDateTime lsd = QDateTime(lastDate, QTime());
#else
        QDateTime lsd = lastDate.startOfDay();
#endif
        ImpRecCandidate c(s,
            QString::number(line), // TODO
            line, QDateTime(lsd));
        bool ok;
        // Transfer (before expense-income because can be detected as it)
        if (reTransfer.exactMatch(s)) {
            std::cout << reTransfer.capturedTexts()
            .join("||").toUtf8().data() << std::endl;
            c.type = ImpRecCandidate::Transfer;
            c.amount = captureMoneySum(reTransfer.cap(1), reTransfer.cap(2), ok);
            if (!ok)
                c.state = ImpRecCandidate::ParseError;
            else {
                c.currName = reTransfer.cap(3);
                c.currName.remove(':');
                c.accName = reTransfer.cap(4);
                c.accName.remove('@');
                c.accToName = reTransfer.cap(5);
                c.accToName.remove('@');
                c.alias = reTransfer.cap(6);
                int colPos  = c.alias.indexOf(":");
                if (colPos==-1) {
                    c.catName = c.alias;
                    c.descr = "";
                }
                else {
                    c.catName = c.alias.left(colPos).trimmed();
                    c.descr = c.alias.mid(colPos+1).trimmed();
                }
                c.alias = "";
                c.state = ImpRecCandidate::UnknownTransType;
            }
        }
        // Expense or income without currency
        else
        if (reIncExp.exactMatch(s)) {
/*
            std::cout << reIncExp.capturedTexts()
                .join("||").toUtf8().data() << std::endl;
*/
            c.type = (reIncExp.cap(1)=="+")
                ? ImpRecCandidate::Income : ImpRecCandidate::Expense;
            c.amount = captureMoneySum(reIncExp.cap(2), reIncExp.cap(3), ok);
            if (!ok)
                c.state = ImpRecCandidate::ParseError;
            else {
                c.currName = reIncExp.cap(4);
                c.currName.remove(':');
                c.accName = reIncExp.cap(5);
                c.accName.remove('@');
                c.alias = reIncExp.cap(6);
                c.alias = c.alias.trimmed(); // 2+ leading spaces added to alias, i don't know why (https://regex101.com/ parsed it correctly)
                int slashPos = c.alias.indexOf('/');
                if (slashPos>-1) {
                    c.catName = c.alias.left(slashPos);
                    c.subcatName = c.alias.mid(slashPos+1);
                    c.alias.clear();
                }
                c.quantity = reIncExp.cap(7).replace(',', '.').toDouble(&ok);
                if (!ok)
                    c.state = ImpRecCandidate::ParseError;
                else {
                    c.unitName = reIncExp.cap(8);
                    c.descr = reIncExp.cap(9).trimmed();
                    c.state = c.alias.isEmpty()
                        ? ImpRecCandidate::UnknownCategory : ImpRecCandidate::UnknownAlias;
                }
            }
        }
        // Expense or income with currency ??? m.b. already
        // Receipt begin and receipt end
        // TODO Other item types

        // Unrecognized line
        else
            c.state = ImpRecCandidate::ParseError;
        candidates << c;
    } while (!ss.atEnd());
    // Debug
/*
    for (const ImpRecCandidate& c: candidates)
        std::cout << "[" << c.source.toUtf8().data() << "] st "

                  << c.state << " typ " << c.type << " sum " << c.amount
                  << " ali " << c.alias.toUtf8().data()
                  << " сc " << c.catName.toUtf8().data()
                  << " сsc " << c.subcatName.toUtf8().data()
                  << std::endl;
*/
    // Done
    closeFile();
    return (analyzeCandidates(db) && !candidates.isEmpty());
}

bool TxtCompactFile::exportRecords(const QString&, HwDatabase&, SubTypeFlags)
{
    return false; // It's read-only format by design
}

int TxtCompactFile::captureMoneySum(const QString& highPart, const QString& lowPart, bool& ok)
{
    QString sNum = lowPart; // process 35 and 35,3 and 35,45
    switch (sNum.length()) {  // Align to integer in low units (cent, kopeck, pfennig etc.)
    case 0:
        sNum = "00";
        break;
    case 1:
        sNum += "0";
        break;
    case 2:
        break;
    default:
        sNum = sNum.left(2);
        _errors << QObject::tr("Too long money sum fractional part: %1,%2")
                       .arg(highPart).arg(lowPart);
        break;
    }
    sNum = highPart+sNum;
    return sNum.toInt(&ok);
}
