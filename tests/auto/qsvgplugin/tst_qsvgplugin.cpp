// Copyright (C) 2016 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only


#include <QtTest/QTest>

#include "../../../src/plugins/imageformats/svg/qsvgiohandler.cpp"
#include <QFile>
#include <QImage>
#include <QString>
#include <QStringList>
#include <QSize>
#include <QVariant>

using namespace Qt::StringLiterals;

class tst_QSvgPlugin : public QObject
{
Q_OBJECT

public:
    tst_QSvgPlugin();
    virtual ~tst_QSvgPlugin();

private slots:
    void checkSize_data();
    void checkSize();
    void checkImageInclude();
    void checkUseInclude();
    void checkUseRecursive_data();
    void checkUseRecursive();
    void encodings_data();
    void encodings();
    void animationProperties();
    void animationFrameReading();
    void staticSvgNoAnimation();
    void formatFromDevice_data();
    void formatFromDevice();
};



tst_QSvgPlugin::tst_QSvgPlugin()
    = default;

tst_QSvgPlugin::~tst_QSvgPlugin()
    = default;

void tst_QSvgPlugin::checkSize_data()
{
    QTest::addColumn<QString>("filename");
    QTest::addColumn<int>("imageHeight");
    QTest::addColumn<int>("imageWidth");

    QTest::newRow("square")              << QFINDTESTDATA("square.svg")              <<  50 <<  50;
    QTest::newRow("square_size")         << QFINDTESTDATA("square_size.svg")         << 200 << 200;
    QTest::newRow("square_size_viewbox") << QFINDTESTDATA("square_size_viewbox.svg") << 200 << 200;
    QTest::newRow("square_viewbox")      << QFINDTESTDATA("square_viewbox.svg")      << 100 << 100;
    QTest::newRow("tall")                << QFINDTESTDATA("tall.svg")                <<  50 <<  25;
    QTest::newRow("tall_size")           << QFINDTESTDATA("tall_size.svg")           << 200 << 100;
    QTest::newRow("tall_size_viewbox")   << QFINDTESTDATA("tall_size_viewbox.svg")   << 200 << 100;
    QTest::newRow("tall_viewbox")        << QFINDTESTDATA("tall_viewbox.svg")        << 100 <<  50;
    QTest::newRow("wide")                << QFINDTESTDATA("wide.svg")                <<  25 <<  50;
    QTest::newRow("wide_size")           << QFINDTESTDATA("wide_size.svg")           << 100 << 200;
    QTest::newRow("wide_size_viewbox")   << QFINDTESTDATA("wide_size_viewbox.svg")   << 100 << 200;
    QTest::newRow("wide_viewbox")        << QFINDTESTDATA("wide_viewbox.svg")        <<  50 << 100;
    QTest::newRow("invalid_xml")         << QFINDTESTDATA("invalid_xml.svg")         <<  0 << 0;
    QTest::newRow("xml_not_svg")         << QFINDTESTDATA("xml_not_svg.svg")         <<  0 << 0;
    QTest::newRow("invalid_then_valid")  << QFINDTESTDATA("invalid_then_valid.svg")  <<  0 << 0;
}

void tst_QSvgPlugin::checkSize()
{
    QFETCH(QString, filename);
    QFETCH(int, imageHeight);
    QFETCH(int, imageWidth);

    QFile file(filename);
    QVERIFY(file.open(QIODevice::ReadOnly));

    QSvgIOHandler plugin;
    plugin.setDevice(&file);

    QImage image;
    plugin.read(&image);

    // Check that plugin survives double load
    QVariant sizeVariant = plugin.option(QImageIOHandler::Size);

    file.close();

    QCOMPARE(imageHeight, image.height());
    QCOMPARE(imageWidth, image.width());

    QSize size = qvariant_cast<QSize>(sizeVariant);
    if (size.isEmpty())
        size = QSize(0, 0); // don't distinguish between null and invalid QSize
    QCOMPARE(size.width(), imageWidth);
    QCOMPARE(size.height(), imageHeight);
}

void tst_QSvgPlugin::checkImageInclude()
{
    const QString filename(QFINDTESTDATA("imageInclude.svg"));
    const QString path = filename.left(filename.size() - strlen("imageInclude.svg"));

    QString msg = uR"(Could not create image from "%1%2notExisting.svg")"_s;
    QTest::ignoreMessage(QtWarningMsg, msg.arg(path, "").toUtf8().data());
    QTest::ignoreMessage(QtWarningMsg, msg.arg(path, "./").toUtf8().data());
    QTest::ignoreMessage(QtWarningMsg, msg.arg(path, "../").toUtf8().data());
    QTest::ignoreMessage(QtWarningMsg, msg.arg(QDir::rootPath(), "").toUtf8().data());
    QTest::ignoreMessage(QtWarningMsg, msg.arg(":/", "").toUtf8().data());
    QTest::ignoreMessage(QtWarningMsg, msg.arg("qrc:///", "").toUtf8().data());
    QTest::ignoreMessage(QtWarningMsg, msg.arg("file:///", "").toUtf8().data());
    QTest::ignoreMessage(QtWarningMsg, msg.arg("http://qt.io/", "").toUtf8().data());

    QFile file(filename);
    QVERIFY(file.open(QIODevice::ReadOnly));

    QSvgIOHandler plugin;
    plugin.setDevice(&file);

    QImage image;
    plugin.read(&image);

    file.close();
}

void tst_QSvgPlugin::checkUseInclude()
{
    QSvgRenderer::setDefaultOptions(QtSvg::AssumeTrustedSource);

    auto ignoreInfo = [info = uR"(Load external document from "%1%2")"_s]
                      (QByteArrayView dir, const char *name) {
        QTest::ignoreMessage(QtInfoMsg, info.arg(dir, name).toUtf8().constData());
    };
    auto ignoreFile = [warn = uR"(^Cannot open file '%1%2', because: .*)"_s]
                      (QByteArrayView dir, const char *name) {
#ifndef Q_OS_ANDROID
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(warn.arg(dir, name).toUtf8().constData()));
#endif
    };
    auto ignoreLink = [warn = uR"(link %1 is undefined!)"_s]
                      (const char *link) {
        QTest::ignoreMessage(QtWarningMsg, warn.arg(link).toUtf8().constData());
    };

    const QString filename(QFINDTESTDATA("useInclude.svg"));
    const QByteArray dir = filename.chopped(strlen("useInclude.svg")).toUtf8();

    ignoreInfo(dir, "useIncludeA.svg");
    ignoreInfo(dir, "useIncludeB.svg");
    ignoreInfo(dir, "useIncludeC.svg");
    ignoreInfo(dir, "useIncludeD.svg");

    QTest::ignoreMessage(QtWarningMsg, "link notExisting.svg has no fragment!");

    ignoreFile(dir, "notExisting.svg");
    ignoreLink("notExisting.svg#myCircle");
    ignoreLink("./notExisting.svg#myCircle");
    ignoreFile(dir.chopped(strlen("qsvgplugin/")), "notExisting.svg");
    ignoreLink("../notExisting.svg#myCircle");
#ifdef Q_OS_WIN
    ignoreFile("C:/", "notExisting.svg");
#else
    ignoreFile("/", "notExisting.svg");
#endif
    ignoreLink("/notExisting.svg#myCircle");
    ignoreFile(":/", "notExisting.svg");
    ignoreLink(":/notExisting.svg#myCircle");
    ignoreFile("qrc:/", "notExisting.svg");
    ignoreLink("qrc:///notExisting.svg#myCircle");
    ignoreFile("file:/", "notExisting.svg");
    ignoreLink("file:///notExisting.svg#myCircle");
    ignoreFile("http:/qt.io/", "notExisting.svg");
    ignoreLink("http://qt.io/notExisting.svg#myCircle");

    QFile file(filename);
    QVERIFY(file.open(QIODevice::ReadOnly));

    QSvgIOHandler plugin;
    plugin.setDevice(&file);

    QImage image;
    plugin.read(&image);

    file.close();

    const QColor red("#ffff0000");
    const QColor blue("#ff0000ff");
    const QColor green("#ff00ff00");
    const QColor transparent("#00000000");

    QCOMPARE(image.pixelColor(32, 32), red);

    QCOMPARE(image.pixelColor(96, 32), red);
    QCOMPARE(image.pixelColor(80, 32), transparent);
    QCOMPARE(image.pixelColor(96, 16), transparent);
    QCOMPARE(image.pixelColor(96, 48), transparent);
    QCOMPARE(image.pixelColor(112, 32), transparent);

    QCOMPARE(image.pixelColor(32, 96), red);
    QCOMPARE(image.pixelColor(16, 96), transparent);
    QCOMPARE(image.pixelColor(32, 80), transparent);
    QCOMPARE(image.pixelColor(32, 112), transparent);
    QCOMPARE(image.pixelColor(48, 96), transparent);

    QCOMPARE(image.pixelColor(96, 96), blue);
    QCOMPARE(image.pixelColor(80, 96), transparent);
    QCOMPARE(image.pixelColor(96, 80), transparent);
    QCOMPARE(image.pixelColor(96, 112), transparent);
    QCOMPARE(image.pixelColor(112, 96), transparent);

    QCOMPARE(image.pixelColor(32, 160), green);

    QCOMPARE(image.pixelColor(96, 160), green);
    QCOMPARE(image.pixelColor(88, 160), transparent);
    QCOMPARE(image.pixelColor(96, 152), transparent);
    QCOMPARE(image.pixelColor(96, 168), transparent);
    QCOMPARE(image.pixelColor(104, 160), transparent);
}

void tst_QSvgPlugin::checkUseRecursive_data()
{
    QTest::addColumn<QString>("filename");
    QTest::addColumn<QStringList>("external");

    QTest::newRow("direct") << "useIncludeR1.svg"
                            << QStringList({"useIncludeR2.svg"});
    QTest::newRow("indirect") << "useIncludeR.svg"
                              << QStringList({"useIncludeR2.svg", "useIncludeR1.svg"});
}

void tst_QSvgPlugin::checkUseRecursive()
{
    QFETCH(QString, filename);
    QFETCH(QStringList, external);

    QSvgRenderer::setDefaultOptions(QtSvg::AssumeTrustedSource);

    auto ignoreInfo = [info = uR"(Load external document from "%1%2")"_s]
                      (QByteArrayView dir, const QString &name) {
        QTest::ignoreMessage(QtInfoMsg, info.arg(dir, name).toUtf8().constData());
    };

    const QString path(QFINDTESTDATA(filename));
    const QByteArray dir = path.chopped(filename.length()).toUtf8();

    for (const auto& ext : external)
        ignoreInfo(dir, ext);
    QTest::ignoreMessage(QtWarningMsg, "Cycles detected in SVG, document discarded.");

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));

    QSvgIOHandler plugin;
    plugin.setDevice(&file);

    QImage image;
    plugin.read(&image);

    file.close();
}

void tst_QSvgPlugin::encodings_data()
{
    QTest::addColumn<QString>("filename");

    QTest::newRow("utf-8") << QFINDTESTDATA("simple_Utf8.svg");
    QTest::newRow("utf-8_z") << QFINDTESTDATA("simple_Utf8.svgz");
    QTest::newRow("utf-16LE") << QFINDTESTDATA("simple_Utf16LE.svg");
    QTest::newRow("utf-16BE") << QFINDTESTDATA("simple_Utf16BE.svg");
    QTest::newRow("utf-32LE") << QFINDTESTDATA("simple_Utf32LE.svg");
    QTest::newRow("utf-32BE") << QFINDTESTDATA("simple_Utf32BE.svg");
    QTest::newRow("utf-32BE_z") << QFINDTESTDATA("simple_Utf32BE.svg.gz");
}

void tst_QSvgPlugin::encodings()
{
    QFETCH(QString, filename);

    {
        QFile file(filename);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(QSvgIOHandler::canRead(&file));
    }

    QFile file(filename);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QSvgIOHandler plugin;
    plugin.setDevice(&file);
    QVERIFY(plugin.canRead());
    QImage img;
    QVERIFY(plugin.read(&img));
    QCOMPARE(img.size(), QSize(50, 50));
}

void tst_QSvgPlugin::animationProperties()
{
    const QString path = QFINDTESTDATA("animated.svg");

    // Each lambda gets a fresh handler to ensure that the result of
    // each getter does not depend on previous calls.
    auto withHandler = [&](auto callback) {
        if (QTest::currentTestFailed())
            return;
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QSvgIOHandler handler;
        handler.setDevice(&file);
        callback(handler);
    };

    withHandler([](QSvgIOHandler &h) { QVERIFY(h.supportsOption(QImageIOHandler::Animation)); });
    withHandler([](QSvgIOHandler &h) { QCOMPARE(h.option(QImageIOHandler::Animation).toBool(), true); });
    withHandler([](QSvgIOHandler &h) { QVERIFY(h.imageCount() > 1); });
    withHandler([](QSvgIOHandler &h) { QVERIFY(h.nextImageDelay() > 0); });
    withHandler([](QSvgIOHandler &h) { QCOMPARE(h.loopCount(), 0); });
    withHandler([](QSvgIOHandler &h) { QCOMPARE(h.currentImageNumber(), -1); });
}

void tst_QSvgPlugin::animationFrameReading()
{
    QFile file(QFINDTESTDATA("animated.svg"));
    QVERIFY(file.open(QIODevice::ReadOnly));

    QSvgIOHandler handler;
    handler.setDevice(&file);

    // Read first frame
    QImage frame;
    QVERIFY(handler.canRead());
    QVERIFY(handler.read(&frame));
    QCOMPARE(frame.size(), QSize(100, 100));
    QCOMPARE(handler.currentImageNumber(), 0);

    // Read all remaining frames sequentially
    const int total = handler.imageCount();
    int framesRead = 1;
    while (handler.canRead() && handler.read(&frame))
        ++framesRead;
    QCOMPARE(framesRead, total);
    QCOMPARE(handler.currentImageNumber(), total - 1);

    // jumpToImage should work
    QVERIFY(handler.jumpToImage(0));
    QVERIFY(handler.read(&frame));
    QCOMPARE(frame.size(), QSize(100, 100));
    QCOMPARE(handler.currentImageNumber(), 0);

    // jumpToImage out of range should fail
    QVERIFY(!handler.jumpToImage(-1));
    QVERIFY(!handler.jumpToImage(total));

    // jumpToNextImage should work
    QVERIFY(handler.jumpToImage(0));
    QVERIFY(handler.jumpToNextImage());
    QVERIFY(handler.read(&frame));
    QCOMPARE(handler.currentImageNumber(), 1);

    // canRead should return false after exhausting all frames
    QVERIFY(handler.jumpToImage(total - 1));
    QVERIFY(handler.read(&frame));
    QCOMPARE(handler.currentImageNumber(), total - 1);
    QVERIFY(!handler.canRead());
    QVERIFY(!handler.read(&frame));
}

void tst_QSvgPlugin::staticSvgNoAnimation()
{
    QFile file(QFINDTESTDATA("square.svg"));
    QVERIFY(file.open(QIODevice::ReadOnly));

    QSvgIOHandler handler;
    handler.setDevice(&file);

    QCOMPARE(handler.option(QImageIOHandler::Animation).toBool(), false);
    QCOMPARE(handler.imageCount(), 1);
    QCOMPARE(handler.nextImageDelay(), 0);
    QCOMPARE(handler.loopCount(), 0);
    QCOMPARE(handler.currentImageNumber(), 0);

    QImage image;
    QVERIFY(handler.read(&image));
    QCOMPARE(handler.currentImageNumber(), 0);
    QCOMPARE(image.size(), QSize(50, 50));

    // Second read should fail for static SVG
    QVERIFY(!handler.read(&image));

    // Jump operations should fail for static SVG
    QVERIFY(!handler.jumpToImage(0));
    QVERIFY(!handler.jumpToNextImage());
}

void tst_QSvgPlugin::formatFromDevice_data()
{
    QTest::addColumn<QString>("filename");
    QTest::addColumn<QByteArray>("format");

    QTest::newRow("svg") << QFINDTESTDATA("simple_Utf8.svg") << "svg"_ba;
    QTest::newRow("svgz") << QFINDTESTDATA("simple_Utf8.svgz") << "svgz"_ba;
}

void tst_QSvgPlugin::formatFromDevice()
{
    QFETCH(QString, filename);
    QFETCH(QByteArray, format);

    QFile file(filename);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray data = file.readAll();

    // The format must be detected from the contents, regardless of which getter
    // triggers loading the document first.
    auto withHandler = [&](auto callback) {
        if (QTest::currentTestFailed())
            return;
        QBuffer buffer;
        buffer.setData(data);
        QVERIFY(buffer.open(QIODevice::ReadOnly));
        QSvgIOHandler handler;
        handler.setDevice(&buffer);
        callback(handler);
        QCOMPARE(handler.format(), format);
    };

    withHandler([](QSvgIOHandler &h) { QVERIFY(h.canRead()); });
    withHandler([](QSvgIOHandler &h) { QVERIFY(h.option(QImageIOHandler::Size).toSize().isValid()); });
    withHandler([](QSvgIOHandler &h) { QCOMPARE(h.imageCount(), 1); });
    withHandler([](QSvgIOHandler &h) {
        QImage image;
        QVERIFY(h.read(&image));
        QCOMPARE(image.size(), QSize(50, 50));
    });
}

QTEST_MAIN(tst_QSvgPlugin)
#include "tst_qsvgplugin.moc"
