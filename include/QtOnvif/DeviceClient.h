#pragma once
#include "CameraConfig.h"
#include "Result.h"
#include <QDateTime>
#include <QMap>

namespace QtOnvif {

struct DeviceInformation
{
    QString manufacturer, model, firmwareVersion, serialNumber, hardwareId;
};

struct Service
{
    QString namespaceUri;
    QUrl xaddr;
    QString version;
};

struct SystemTime
{
    QDateTime utc;
    QString timeZone;
    bool daylightSavings = false;
    bool ntp = false;
};

class DeviceClient
{
public:
    explicit DeviceClient(const CameraConfig &config) : m_config(config) {}
    Result<DeviceInformation> getDeviceInformation() const;
    Result<SystemTime> getSystemDateAndTime() const;
    Result<> setSystemDateAndTime(const QString &timeZone = "CST-8") const;
    Result<QMap<QString, QUrl>> getCapabilities() const;
    Result<QList<Service>> getServices() const;

private:
    CameraConfig m_config;
};

} // namespace QtOnvif
