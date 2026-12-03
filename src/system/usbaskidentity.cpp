#include "carfish/system/usbaskidentity.h"

#include <QFile>

#include <random>

namespace carfish {

bool parseUsbAskIdentity(const QString &name, UsbAskIdentity *identity)
{
    const QString n = name.trimmed().toLower();
    if (n.isEmpty() || n == QLatin1String("native")) {
        *identity = UsbAskIdentity::Native;
        return true;
    }
    if (n == QLatin1String("google")) {
        *identity = UsbAskIdentity::Google;
        return true;
    }
    return false;
}

QString usbAskIdentityName(UsbAskIdentity identity)
{
    switch (identity) {
    case UsbAskIdentity::Google:
        return QStringLiteral("google");
    case UsbAskIdentity::Native:
        break;
    }
    return QStringLiteral("native");
}

UsbGadgetIdentity googleAskIdentity(const QString &serialNumber)
{
    UsbGadgetIdentity id;
    id.vendorId = QStringLiteral("0x18d1");
    id.productId = QStringLiteral("0x4ee1");
    id.manufacturer = QStringLiteral("Google");
    id.product = QStringLiteral("Pixel 8");
    id.serialNumber = serialNumber;
    return id;
}

QString askSerialNumber(const QByteArray &randomBytes)
{
    return QString::fromLatin1(randomBytes.left(6).toHex().toUpper());
}

QString freshAskSerialNumber()
{
    std::random_device rd;
    QByteArray bytes(6, '\0');
    for (int i = 0; i < bytes.size(); ++i)
        bytes[i] = char(rd() & 0xff);
    return askSerialNumber(bytes);
}

static QString identityPath(const QString &gadget, const char *name)
{
    return gadget + QLatin1Char('/') + QLatin1String(name);
}

static QString readValue(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromLatin1(f.readAll()).trimmed();
}

static bool writeValue(const QString &path, const QString &value)
{
    if (value.isEmpty())
        return true;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    const QByteArray data = (value + QLatin1Char('\n')).toLatin1();
    return f.write(data) == data.size();
}

UsbGadgetIdentity readGadgetIdentity(const QString &gadget)
{
    UsbGadgetIdentity id;
    id.vendorId = readValue(identityPath(gadget, "idVendor"));
    id.productId = readValue(identityPath(gadget, "idProduct"));
    id.manufacturer = readValue(identityPath(gadget, "strings/0x409/manufacturer"));
    id.product = readValue(identityPath(gadget, "strings/0x409/product"));
    id.serialNumber = readValue(identityPath(gadget, "strings/0x409/serialnumber"));
    return id;
}

bool writeGadgetIdentity(const QString &gadget, const UsbGadgetIdentity &identity)
{
    // Every field is attempted, so one failed write does not leave the rest
    // of the identity unwritten.
    bool ok = writeValue(identityPath(gadget, "idVendor"), identity.vendorId);
    ok = writeValue(identityPath(gadget, "idProduct"), identity.productId) && ok;
    ok = writeValue(identityPath(gadget, "strings/0x409/manufacturer"), identity.manufacturer) && ok;
    ok = writeValue(identityPath(gadget, "strings/0x409/product"), identity.product) && ok;
    ok = writeValue(identityPath(gadget, "strings/0x409/serialnumber"), identity.serialNumber) && ok;
    return ok;
}

} // namespace carfish
