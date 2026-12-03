#include "carfish/usbgadgetclient.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>

namespace carfish {

static const QString kPath = QStringLiteral("/org/carfish/Usb");
static const QString kIface = QStringLiteral("org.carfish.Usb1");

UsbGadgetClient::UsbGadgetClient(QObject *parent, const QString &service)
    : QObject(parent)
    , m_service(service)
{
    QDBusConnection bus = QDBusConnection::systemBus();
    bus.connect(m_service, kPath, kIface, QStringLiteral("Ready"), this, SIGNAL(ready(QString)));
    bus.connect(m_service, kPath, kIface, QStringLiteral("Failed"), this, SIGNAL(failed(QString)));
    bus.connect(m_service, kPath, kIface, QStringLiteral("Log"), this, SIGNAL(log(QString)));
    // StartRequested carries (model, serial) on the bus; we forward only the
    // model. Qt D-Bus matches on the signal name and drops the trailing arg.
    bus.connect(m_service, kPath, kIface, QStringLiteral("StartRequested"),
                this, SIGNAL(startRequested(QString)));
}

UsbGadgetClient::~UsbGadgetClient()
{
    stop();
}

void UsbGadgetClient::start()
{
    if (m_started)
        return;
    m_started = true;
    QDBusInterface usb(m_service, kPath, kIface, QDBusConnection::systemBus());
    const QString identity = m_askIdentity.trimmed().toLower();
    if (identity.isEmpty() || identity == QLatin1String("native")) {
        usb.asyncCall(QStringLiteral("Start"));
        return;
    }
    // Only helpers that know ask identities have this method; say so when an
    // older one refuses it instead of waiting silently.
    auto *watcher = new QDBusPendingCallWatcher(
        usb.asyncCall(QStringLiteral("StartWithAskIdentity"), identity), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, identity](QDBusPendingCallWatcher *w) {
        if (w->isError())
            emit failed(QStringLiteral("the USB helper cannot use ask identity \"%1\": %2")
                            .arg(identity, w->error().message()));
        w->deleteLater();
    });
}

void UsbGadgetClient::stop()
{
    if (!m_started)
        return;
    m_started = false;
    QDBusInterface usb(m_service, kPath, kIface, QDBusConnection::systemBus());
    usb.asyncCall(QStringLiteral("Stop"));
}

} // namespace carfish
