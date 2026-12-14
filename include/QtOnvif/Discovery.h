#pragma once
#include "Result.h"
#include <QUrl>

namespace QtOnvif {

struct DiscoveredDevice
{
    QString address, types, scopes;
    QList<QUrl> xaddrs;
};

class Discovery
{
public:
    Result<QList<DiscoveredDevice>> discover(const QString &localIPv4, int timeoutMs = 3000) const;
};

} // namespace QtOnvif
