#pragma once

#include <QByteArray>
#include <QString>

namespace carfish {

// The USB identity the phone shows the car while UsbGadget waits for the car's
// AOA START (the "ask phase", docs/transport-usb.md).
//
// Native (the default) keeps the phone's own vendor id and strings. Google is
// opt-in for head units that only start AOA on a Google vendor id: a Volvo S60
// (Sensus) never sent GET_PROTOCOL to the phone as MediaTek 0e8d:0a07, but sent
// GET_PROTOCOL, SEND_STRING and START within 1 s to 18d1:4ee1 "Google" /
// "Pixel 8". The same car ignored a serial number after a failed session, so
// every Google attempt gets a fresh serial number.
enum class UsbAskIdentity {
    Native,
    Google,
};

// "native" (or empty) and "google", case-insensitive. False for anything else.
bool parseUsbAskIdentity(const QString &name, UsbAskIdentity *identity);
QString usbAskIdentityName(UsbAskIdentity identity);

// What a configfs gadget shows on the bus: idVendor, idProduct and the
// strings/0x409 manufacturer, product and serialnumber. Empty fields are
// "unknown" and are neither written nor restored.
struct UsbGadgetIdentity {
    QString vendorId;      // e.g. "0x18d1"
    QString productId;     // e.g. "0x4ee1"
    QString manufacturer;
    QString product;
    QString serialNumber;

    bool operator==(const UsbGadgetIdentity &o) const
    {
        return vendorId == o.vendorId && productId == o.productId && manufacturer == o.manufacturer
            && product == o.product && serialNumber == o.serialNumber;
    }
};

// 18d1:4ee1 "Google" / "Pixel 8" with the given serial number: the identity the
// Volvo S60 answered with AOA START.
UsbGadgetIdentity googleAskIdentity(const QString &serialNumber);

// Twelve upper-case hex digits from the first six bytes of randomBytes
// (fewer bytes give fewer digits).
QString askSerialNumber(const QByteArray &randomBytes);
// A new random askSerialNumber() (std::random_device), one per attempt.
QString freshAskSerialNumber();

// Read / write a gadget directory's identity (gadget = .../usb_gadget/g1).
// writeGadgetIdentity skips empty fields and is false if any write failed.
UsbGadgetIdentity readGadgetIdentity(const QString &gadget);
bool writeGadgetIdentity(const QString &gadget, const UsbGadgetIdentity &identity);

} // namespace carfish
