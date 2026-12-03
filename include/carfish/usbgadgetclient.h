#pragma once

#include <QObject>
#include <QString>

namespace carfish {

// App-side proxy for the privileged USB gadget switch (UsbGadget, exported on
// the system bus as interface org.carfish.Usb1 at /org/carfish/Usb). The app
// runs as the unprivileged device user and cannot touch configfs / usb-moded;
// it asks the helper to wait for the car's AOA START and rebuild the gadget as
// a FunctionFS accessory, then receives the FunctionFS mount dir to open with
// UsbFfsTransport. See docs/dbus-helper.md.
class UsbGadgetClient : public QObject
{
    Q_OBJECT
public:
    // service: the bus name the helper owns (see system/usbgadget.h).
    explicit UsbGadgetClient(QObject *parent = nullptr,
                             const QString &service = QStringLiteral("org.carfish.Helper"));
    ~UsbGadgetClient() override;

    // Identity shown to the car while the helper waits for AOA START: "native"
    // (default, the phone's own) or "google" (opt-in for head units that only
    // start AOA on Google's vendor id; see system/usbaskidentity.h). Set
    // before start().
    void setAskIdentity(const QString &identity) { m_askIdentity = identity; }
    QString askIdentity() const { return m_askIdentity; }

    void start(); // begin the AOA wait + gadget switch
    void stop();  // tear down and restore usb-moded

signals:
    void ready(const QString &ffsDir);          // gadget bound; ep0/ep1/ep2 ready
    void startRequested(const QString &model);  // AOA START seen (diagnostic)
    void failed(const QString &reason);
    void log(const QString &line);

private:
    QString m_service;
    QString m_askIdentity;
    bool m_started = false;
};

} // namespace carfish
