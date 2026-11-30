#include <QtTest>
#include "domain/money.h"
#include "domain/rationalmoney.h"
#include "domain/amountconversionservice.h"
#include "domain/domainerror.h"

class CoreTests : public QObject
{
    Q_OBJECT
private slots:
    void moneyParsing();
    void monthToYear();
    void rounding();
    void allPeriodConversions();
};

void CoreTests::moneyParsing()
{
    QCOMPARE(QString::fromStdString(Money::fromDecimalString("12.30").toDecimalString()), QString("12.30"));
    QCOMPARE(Money::fromDecimalString("0").kopecks(), qint64(0));
    QVERIFY_EXCEPTION_THROWN(Money::fromDecimalString("-1"), DomainError);
}

void CoreTests::monthToYear()
{
    AmountConversionService service;
    auto result = service.convert(Money::fromDecimalString("100.00"), Period::Month, Period::Year);
    QCOMPARE(result.roundToMoney().kopecks(), qint64(120000));
}

void CoreTests::rounding()
{
    RationalMoney value(10001, 2);
    QCOMPARE(value.roundToMoney().kopecks(), qint64(5001));
}

void CoreTests::allPeriodConversions()
{
    AmountConversionService service;
    for (const auto source : allPeriods)
        for (const auto target : allPeriods)
            QVERIFY(service.convert(Money::fromDecimalString("1.00"), source, target).roundToMoney().kopecks() >= 0);
}

QTEST_MAIN(CoreTests)
#include "core_tests.moc"
