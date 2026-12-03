// The USB ask identity (system/usbaskidentity.h): names, the Google identity,
// fresh serial numbers, and showing / restoring an identity on a fake configfs
// gadget directory.
#include <carfish/system/usbaskidentity.h>

#include <QDir>
#include <QFile>
#include <QRegExp>
#include <QTemporaryDir>
#include <QtTest>

using namespace carfish;

namespace {

void writeText(const QString &path, const QByteArray &text)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(text);
}

// A gadget as usb-moded leaves it on a MediaTek Sailfish phone (mtp_mode).
void makeNativeGadget(const QString &gadget)
{
    QVERIFY(QDir().mkpath(gadget + QStringLiteral("/strings/0x409")));
    writeText(gadget + QStringLiteral("/idVendor"), "0x0e8d\n");
    writeText(gadget + QStringLiteral("/idProduct"), "0x0a07\n");
    writeText(gadget + QStringLiteral("/strings/0x409/manufacturer"), "Jolla\n");
    writeText(gadget + QStringLiteral("/strings/0x409/product"), "Jolla Phone\n");
    writeText(gadget + QStringLiteral("/strings/0x409/serialnumber"), "0123456789\n");
}

UsbGadgetIdentity nativeIdentity()
{
    UsbGadgetIdentity id;
    id.vendorId = QStringLiteral("0x0e8d");
    id.productId = QStringLiteral("0x0a07");
    id.manufacturer = QStringLiteral("Jolla");
    id.product = QStringLiteral("Jolla Phone");
    id.serialNumber = QStringLiteral("0123456789");
    return id;
}

} // namespace

class TestUsbAskIdentity : public QObject
{
    Q_OBJECT
private slots:
    void parseNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("ok");
        QTest::addColumn<int>("identity");
        const int native = int(UsbAskIdentity::Native);
        const int google = int(UsbAskIdentity::Google);
        QTest::newRow("empty is native") << QString() << true << native;
        QTest::newRow("native") << QStringLiteral("native") << true << native;
        QTest::newRow("google") << QStringLiteral("google") << true << google;
        QTest::newRow("case and spaces") << QStringLiteral(" Google\n") << true << google;
        QTest::newRow("unknown") << QStringLiteral("pixel") << false << native;
    }
    void parseNames()
    {
        QFETCH(QString, name);
        QFETCH(bool, ok);
        QFETCH(int, identity);
        UsbAskIdentity parsed = UsbAskIdentity::Native;
        QCOMPARE(parseUsbAskIdentity(name, &parsed), ok);
        QCOMPARE(int(parsed), identity);
    }

    void namesRoundTrip()
    {
        for (UsbAskIdentity id : { UsbAskIdentity::Native, UsbAskIdentity::Google }) {
            UsbAskIdentity parsed = UsbAskIdentity::Native;
            QVERIFY(parseUsbAskIdentity(usbAskIdentityName(id), &parsed));
            QCOMPARE(int(parsed), int(id));
        }
    }

    void googleIdentity()
    {
        const UsbGadgetIdentity id = googleAskIdentity(QStringLiteral("ABCDEF012345"));
        QCOMPARE(id.vendorId, QStringLiteral("0x18d1"));
        QCOMPARE(id.productId, QStringLiteral("0x4ee1"));
        QCOMPARE(id.manufacturer, QStringLiteral("Google"));
        QCOMPARE(id.product, QStringLiteral("Pixel 8"));
        QCOMPARE(id.serialNumber, QStringLiteral("ABCDEF012345"));
    }

    void serialFromBytes()
    {
        QCOMPARE(askSerialNumber(QByteArray::fromHex("0123456789abcdef")), QStringLiteral("0123456789AB"));
        QCOMPARE(askSerialNumber(QByteArray::fromHex("00ff")), QStringLiteral("00FF"));
    }

    void freshSerialPerAttempt()
    {
        const QString a = freshAskSerialNumber();
        const QString b = freshAskSerialNumber();
        QVERIFY(QRegExp(QStringLiteral("[0-9A-F]{12}")).exactMatch(a));
        QVERIFY(QRegExp(QStringLiteral("[0-9A-F]{12}")).exactMatch(b));
        QVERIFY(a != b); // 48 random bits: a repeat means the generator is broken
    }

    void showThenRestore()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString gadget = tmp.path() + QStringLiteral("/g1");
        makeNativeGadget(gadget);

        const UsbGadgetIdentity saved = readGadgetIdentity(gadget);
        QCOMPARE(saved, nativeIdentity());

        const UsbGadgetIdentity google = googleAskIdentity(QStringLiteral("00112233AABB"));
        QVERIFY(writeGadgetIdentity(gadget, google));
        QCOMPARE(readGadgetIdentity(gadget), google);

        QVERIFY(writeGadgetIdentity(gadget, saved));
        QCOMPARE(readGadgetIdentity(gadget), nativeIdentity());
    }

    void emptyFieldsAreNotWritten()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString gadget = tmp.path() + QStringLiteral("/g1");
        makeNativeGadget(gadget);

        UsbGadgetIdentity partial;
        partial.vendorId = QStringLiteral("0x18d1");
        QVERIFY(writeGadgetIdentity(gadget, partial));

        UsbGadgetIdentity expected = nativeIdentity();
        expected.vendorId = QStringLiteral("0x18d1");
        QCOMPARE(readGadgetIdentity(gadget), expected);
    }

    void writeToMissingGadgetFails()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(!writeGadgetIdentity(tmp.path() + QStringLiteral("/missing"),
                                     googleAskIdentity(QStringLiteral("00112233AABB"))));
        QCOMPARE(readGadgetIdentity(tmp.path() + QStringLiteral("/missing")), UsbGadgetIdentity());
    }
};

QTEST_GUILESS_MAIN(TestUsbAskIdentity)
#include "test_usbaskidentity.moc"
