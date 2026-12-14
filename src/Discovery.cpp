#include <QtOnvif/Discovery.h>
#include "SoapClient.h"
#include "soapwsddProxy.h"
#include "wsaapi.h"
#include <QDeadlineTimer>
#include <QHostAddress>
#include <QSet>

namespace QtOnvif {

Q_LOGGING_CATEGORY(discoveryLog, "qtonvif.discovery")

Result<QList<DiscoveredDevice>> Discovery::discover(const QString &localIPv4, int timeoutMs) const
{
    const QHostAddress local(localIPv4);
    if (local.protocol() != QAbstractSocket::IPv4Protocol || timeoutMs <= 0 || timeoutMs > 60000)
        return Status::failure("Expected local IPv4 address and timeout of 1..60000 ms");

    in_addr iface{};
    iface.s_addr = htonl(local.toIPv4Address());
    wsddProxy proxy{static_cast<soap_mode>(SOAP_IO_UDP)};
    auto *ctx = proxy.soap;
    soap_set_version(ctx, 2);
    ctx->ipv4_multicast_if = reinterpret_cast<char *>(&iface);
    ctx->ipv4_multicast_ttl = 1;
    ctx->send_timeout = 5;
    if (!soap_valid_socket(soap_bind(ctx, localIPv4.toLatin1().constData(), 0, 0)))
        return Status::failure("UDP bind failed for " + localIPv4, ctx->error);
    if (setsockopt(ctx->master, IPPROTO_IP, IP_MULTICAST_IF,
                   reinterpret_cast<const char *>(&iface), sizeof(iface)) != 0)
        return Status::failure("IP_MULTICAST_IF failed");

    // wsdd5.h uses the 2005/04 Action, not the Proxy's default 2009/01 Action.
    const char *action = SOAP_NAMESPACE_OF_wsdd "/Probe";
    const QByteArray id(soap_wsa_rand_uuid(ctx));
    if (id.isEmpty() || soap_wsa_request(ctx, id.constData(),
            "urn:schemas-xmlsoap-org:ws:2005:04:discovery", action) != SOAP_OK)
        return Status::failure("Failed to create WS-Addressing header", ctx->error);

    wsdd__ProbeType request{};
    soap_default_wsdd__ProbeType(ctx, &request);
    qCDebug(discoveryLog) << "Probe:" << id << "Interface:" << localIPv4;
    if (proxy.send_Probe("soap.udp://239.255.255.250:3702", action, &request) != SOAP_OK)
        return Status::failure("Probe send failed", ctx->error);

    QList<DiscoveredDevice> devices;
    QSet<QString> seen;
    QDeadlineTimer deadline(timeoutMs);
    while (!deadline.hasExpired())
    {
        proxy.destroy();
        if (!soap_valid_socket(soap_accept(ctx)))
            return Status::failure("Discovery socket failed", ctx->error);
        ctx->recv_timeout = -1000 * int(qMax<qint64>(1, deadline.remainingTime()));
        __wsdd__ProbeMatches response{};
        const int code = proxy.recv_ProbeMatches(response);
        if (code == SOAP_EOF && !ctx->errnum)
            break;
        if (code != SOAP_OK)
        {
            if (ctx->errnum)
                return Status::failure("ProbeMatches receive failed", code);
            qCWarning(discoveryLog) << "Ignored unexpected UDP message:" << code;
            continue;
        }
        const auto *header = ctx->header;
        const auto *matches = response.wsdd__ProbeMatches;
        if (!header || !matches || !matches->ProbeMatch)
            continue;
        const auto *relation = header->wsa5__RelatesTo;
        if (relation && relation->__item && id != relation->__item)
            continue;

        qCDebug(discoveryLog) << "ProbeMatches:" << header->wsa5__MessageID
                              << "Count:" << matches->__sizeProbeMatch;
        if (const auto *seq = header->wsdd__AppSequence)
            qCDebug(discoveryLog) << "Instance:" << seq->InstanceId << "Sequence:" << seq->SequenceId
                                  << "MessageNumber:" << seq->MessageNumber;
        for (int i = 0; i < matches->__sizeProbeMatch; ++i)
        {
            const auto &match = matches->ProbeMatch[i];
            DiscoveredDevice device;
            device.address = QString::fromUtf8(match.wsa5__EndpointReference.Address);
            device.types = QString::fromUtf8(match.Types);
            if (match.Scopes)
                device.scopes = QString::fromUtf8(match.Scopes->__item);
            const auto addresses = QString::fromUtf8(match.XAddrs).simplified();
            const auto key = device.address.isEmpty() ? addresses : device.address;
            if (key.isEmpty() || seen.contains(key))
                continue;
            seen.insert(key);
            qCDebug(discoveryLog) << "Endpoint:" << device.address << "Types:" << device.types
                                  << "Scopes:" << device.scopes << "MetadataVersion:" << match.MetadataVersion;
            for (const auto &item : addresses.split(' ', Qt::SkipEmptyParts))
            {
                const QUrl url(item);
                qCDebug(discoveryLog) << "XAddr:" << logUrl(url);
                device.xaddrs.append(url);
            }
            devices.append(device);
        }
    }
    return devices;
}

} // namespace QtOnvif
