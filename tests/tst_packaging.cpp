#include <QtTest>

#include "core/Packaging.h"

// Проверки правил упаковки из REQ-FUNC-007
class TestPackaging : public QObject {
    Q_OBJECT

private slots:
    void minSheets_data()
    {
        QTest::addColumn<int>("stems");
        QTest::addColumn<int>("sheets");
        QTest::newRow("пусто") << 0 << 0;
        QTest::newRow("1 стебель — всё равно 2 листа") << 1 << 2;
        QTest::newRow("10 стеблей") << 10 << 2;
        QTest::newRow("11 стеблей") << 11 << 3;
        QTest::newRow("15 стеблей") << 15 << 3;
        QTest::newRow("51 стебель") << 51 << 11;
    }
    void minSheets()
    {
        QFETCH(int, stems);
        QFETCH(int, sheets);
        QCOMPARE(fb::minSheets(stems), sheets);
    }

    void box_data()
    {
        QTest::addColumn<int>("stems");
        QTest::addColumn<QString>("size");
        QTest::newRow("9 — S") << 9 << QStringLiteral("S");
        QTest::newRow("10 — M") << 10 << QStringLiteral("M");
        QTest::newRow("15 — M") << 15 << QStringLiteral("M");
        QTest::newRow("36 — XL") << 36 << QStringLiteral("XL");
    }
    void box()
    {
        QFETCH(int, stems);
        QFETCH(QString, size);
        const int i = fb::smallestFitting(fb::boxSizes(), stems);
        QVERIFY(i >= 0);
        QCOMPARE(fb::boxSizes()[i].id, size);
    }

    void tooBigForBox()
    {
        QCOMPARE(fb::smallestFitting(fb::boxSizes(), 52), -1);
    }

    void variantsDifferByKindAndPhoto()
    {
        for (const QString& pack : { QStringLiteral("paper"), QStringLiteral("box"), QStringLiteral("basket") }) {
            QVERIFY(fb::packTypePhoto(pack).endsWith(QLatin1String(".jpg")));
            const auto& list = fb::packVariants(pack);
            QCOMPARE(list.size(), fb::packColors().size());
            QSet<QString> photos;
            QSet<QString> kinds;
            for (const fb::PackVariant& v : list) {
                QVERIFY(!v.title.isEmpty() && !v.kind.isEmpty() && !v.group.isEmpty());
                QVERIFY(v.photo.endsWith(QLatin1String(".jpg")));
                photos.insert(v.photo);
                kinds.insert(v.kind);
            }
            // у каждого варианта своё реальное фото и разные виды/фактуры (матовая, глянцевая, бархат и т.д.)
            QCOMPARE(photos.size(), list.size());
            QVERIFY(kinds.size() >= 4);
        }
    }
};

QTEST_APPLESS_MAIN(TestPackaging)
#include "tst_packaging.moc"
