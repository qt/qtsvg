// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <qtest.h>

#include <QByteArray>
#include <QSvgRenderer>

using namespace Qt::Literals::StringLiterals;

class tst_QSvgHandler : public QObject
{
    Q_OBJECT

public:
    tst_QSvgHandler() = default;
    virtual ~tst_QSvgHandler() = default;

private slots:
    void use_fanout_data();
    void use_fanout();
};

void tst_QSvgHandler::use_fanout_data()
{
    QTest::addColumn<QByteArray>("svg");

    auto makeUseFanout = [](int n) {
        QByteArray svg;
        svg += R"(<svg width="10" height="10"><defs>)"_ba;
        // Groups from 0 up to n-1, each with two <use> pointing one level deeper.
        for (int i = 0; i < n; ++i) {
            svg += R"(<g id="g)"_ba + QByteArray::number(i) + R"(">)"_ba;
            svg += R"(<use xlink:href="#g)"_ba + QByteArray::number(i + 1) + R"("/>)"_ba;
            svg += R"(<use xlink:href="#g)"_ba + QByteArray::number(i + 1) + R"("/>)"_ba;
            svg += "</g>"_ba;
        }
        // Terminal node referenced by g(n-1).
        svg += R"(<rect id="g)"_ba + QByteArray::number(n) + R"(" width="5" height="5"/>)"_ba;
        // Root <use> pointing to g0.
        svg += R"(</defs><use xlink:href="#g0"/></svg>)"_ba;
        return svg;
    };

    QTest::newRow("N=20") << makeUseFanout(20);
    QTest::newRow("N=24") << makeUseFanout(24);
    QTest::newRow("N=28") << makeUseFanout(28);
}

void tst_QSvgHandler::use_fanout()
{
    QFETCH(QByteArray, svg);

    QBENCHMARK {
        QSvgRenderer renderer(svg);
    }
}

QTEST_MAIN(tst_QSvgHandler)
#include "tst_qsvghandler.moc"
