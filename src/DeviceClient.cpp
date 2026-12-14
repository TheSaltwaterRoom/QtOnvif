#include <QtOnvif/DeviceClient.h>
#include "SoapClient.h"
#include "soapDeviceBindingProxy.h"
#include <QXmlStreamReader>

namespace QtOnvif {

Q_LOGGING_CATEGORY(deviceLog, "qtonvif.device")

Result<DeviceInformation> DeviceClient::getDeviceInformation() const
{
    const auto url = m_config.deviceUrl.toEncoded();
    DeviceBindingProxy proxy(url.constData());
    _tds__GetDeviceInformation request{};
    _tds__GetDeviceInformationResponse response{};
    const auto status = invoke(proxy.soap, m_config, m_config.deviceUrl, "GetDeviceInformation", [&] {
        return proxy.GetDeviceInformation(&request, response);
    });
    if (!status.success)
        return status;
    DeviceInformation info{QString::fromStdString(response.Manufacturer),
                           QString::fromStdString(response.Model),
                           QString::fromStdString(response.FirmwareVersion),
                           QString::fromStdString(response.SerialNumber),
                           QString::fromStdString(response.HardwareId)};
    qCDebug(deviceLog) << "Manufacturer:" << info.manufacturer << "Model:" << info.model
                       << "Firmware:" << info.firmwareVersion << "Serial:" << info.serialNumber
                       << "Hardware:" << info.hardwareId;
    return info;
}

Result<SystemTime> DeviceClient::getSystemDateAndTime() const
{
    const auto url = m_config.deviceUrl.toEncoded();
    DeviceBindingProxy proxy(url.constData());
    _tds__GetSystemDateAndTime request{};
    _tds__GetSystemDateAndTimeResponse response{};
    const auto status = invoke(proxy.soap, m_config, m_config.deviceUrl, "GetSystemDateAndTime", [&] {
        return proxy.GetSystemDateAndTime(&request, response);
    });
    if (!status.success)
        return status;
    const auto *clock = response.SystemDateAndTime;
    if (!clock)
        return Status::failure("Missing SystemDateAndTime");

    SystemTime result;
    result.ntp = clock->DateTimeType == tt__SetDateTimeType__NTP;
    result.daylightSavings = clock->DaylightSavings;
    if (clock->TimeZone)
        result.timeZone = QString::fromStdString(clock->TimeZone->TZ);
    const auto *utc = clock->UTCDateTime;
    if (utc && utc->Date && utc->Time)
        result.utc = QDateTime(QDate(utc->Date->Year, utc->Date->Month, utc->Date->Day),
                               QTime(utc->Time->Hour, utc->Time->Minute, utc->Time->Second), Qt::UTC);
    qCDebug(deviceLog) << "UTC:" << result.utc << "TZ:" << result.timeZone
                       << "DST:" << result.daylightSavings << "NTP:" << result.ntp;
    const auto *local = clock->LocalDateTime;
    if (local && local->Date && local->Time)
        qCDebug(deviceLog) << "Local:" << QDate(local->Date->Year, local->Date->Month, local->Date->Day)
                           << QTime(local->Time->Hour, local->Time->Minute, local->Time->Second);
    return result;
}

Result<> DeviceClient::setSystemDateAndTime(const QString &timeZone) const
{
    const auto url = m_config.deviceUrl.toEncoded();
    DeviceBindingProxy proxy(url.constData());
    _tds__SetSystemDateAndTime request{};
    _tds__SetSystemDateAndTimeResponse response{};
    tt__TimeZone zone{};
    zone.TZ = timeZone.toStdString();
    tt__Date date{};
    tt__Time time{};
    tt__DateTime utc{};
    utc.Date = &date;
    utc.Time = &time;
    request.UTCDateTime = &utc;
    request.TimeZone = &zone;
    request.DateTimeType = tt__SetDateTimeType__Manual;
    request.DaylightSavings = false;
    const auto status = invoke(proxy.soap, m_config, m_config.deviceUrl, "SetSystemDateAndTime", [&] {
        // Refresh UTC on the authenticated retry as well.
        const auto now = QDateTime::currentDateTimeUtc();
        date.Year = now.date().year();
        date.Month = now.date().month();
        date.Day = now.date().day();
        time.Hour = now.time().hour();
        time.Minute = now.time().minute();
        time.Second = now.time().second();
        qCDebug(deviceLog) << "Manual UTC:" << now << "TZ:" << timeZone;
        return proxy.SetSystemDateAndTime(&request, response);
    });
    return status;
}

Result<QMap<QString, QUrl>> DeviceClient::getCapabilities() const
{
    const auto url = m_config.deviceUrl.toEncoded();
    DeviceBindingProxy proxy(url.constData());
    _tds__GetCapabilities request{};
    _tds__GetCapabilitiesResponse response{};
    request.Category.push_back(tt__CapabilityCategory__All);
    const auto status = invoke(proxy.soap, m_config, m_config.deviceUrl, "GetCapabilities", [&] {
        return proxy.GetCapabilities(&request, response);
    });
    if (!status.success)
        return status;
    const auto *caps = response.Capabilities;
    if (!caps)
        return Status::failure("Missing Capabilities");

    QMap<QString, QUrl> addresses;
    auto add = [&](const QString &name, const auto *service) {
        if (service)
        {
            const QUrl address(QString::fromStdString(service->XAddr));
            addresses.insert(name, address);
            qCDebug(deviceLog) << name << "XAddr:" << logUrl(address);
        }
    };
    add("Device", caps->Device);
    add("Media", caps->Media);
    add("PTZ", caps->PTZ);
    add("Imaging", caps->Imaging);
    add("Events", caps->Events);
    add("Analytics", caps->Analytics);
    if (const auto *ext = caps->Extension)
    {
        add("DeviceIO", ext->DeviceIO);
        add("Display", ext->Display);
        add("Recording", ext->Recording);
        add("Search", ext->Search);
        add("Replay", ext->Replay);
        add("Receiver", ext->Receiver);
        add("AnalyticsDevice", ext->AnalyticsDevice);
    }
    return addresses;
}

Result<QList<Service>> DeviceClient::getServices() const
{
    const auto url = m_config.deviceUrl.toEncoded();
    DeviceBindingProxy proxy(url.constData());
    _tds__GetServices request{};
    _tds__GetServicesResponse response{};
    request.IncludeCapability = true;
    const auto status = invoke(proxy.soap, m_config, m_config.deviceUrl, "GetServices", [&] {
        return proxy.GetServices(&request, response);
    });
    if (!status.success)
        return status;
    QList<Service> services;
    for (const auto *entry : response.Service)
    {
        if (!entry)
            continue;
        Service service;
        service.namespaceUri = QString::fromStdString(entry->Namespace);
        service.xaddr = QUrl(QString::fromStdString(entry->XAddr));
        if (entry->Version)
            service.version = QString("%1.%2").arg(entry->Version->Major)
                                               .arg(entry->Version->Minor, 2, 10, QChar('0'));
        qCDebug(deviceLog) << "Namespace:" << service.namespaceUri << "XAddr:"
                           << logUrl(service.xaddr) << "Version:" << service.version;
        if (entry->Capabilities && entry->Capabilities->__any)
        {
            QXmlStreamReader xml;
            xml.setNamespaceProcessing(false);
            xml.addData(QString::fromUtf8(entry->Capabilities->__any));
            while (!xml.atEnd())
            {
                xml.readNext();
                if (!xml.isStartElement())
                    continue;
                qCDebug(deviceLog) << xml.qualifiedName();
                for (const auto &attr : xml.attributes())
                {
                    const auto name = attr.qualifiedName().toString();
                    const bool sensitive = name.contains("password", Qt::CaseInsensitive)
                        || name.contains("username", Qt::CaseInsensitive)
                        || name.contains("secret", Qt::CaseInsensitive);
                    qCDebug(deviceLog) << name << (sensitive ? "***" : attr.value().toString());
                }
            }
            if (xml.hasError())
                qCWarning(deviceLog) << xml.errorString();
        }
        services.append(service);
    }
    return services;
}

} // namespace QtOnvif
