#include <QtOnvif/PtzClient.h>
#include "SoapClient.h"
#include "soapPTZBindingProxy.h"

namespace QtOnvif {

Q_LOGGING_CATEGORY(ptzLog, "qtonvif.ptz")

Result<PtzOptions> PtzClient::getConfigurationOptions(const QString &configurationToken) const
{
    const auto url = m_endpoint.toEncoded();
    PTZBindingProxy proxy(url.constData());
    _tptz__GetConfigurationOptions request{};
    _tptz__GetConfigurationOptionsResponse response{};
    request.ConfigurationToken = configurationToken.toStdString();
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "GetConfigurationOptions", [&] {
        return proxy.GetConfigurationOptions(&request, response);
    });
    if (!status.success)
        return status;
    const auto *options = response.PTZConfigurationOptions;
    if (!options)
        return Status::failure("Missing PTZConfigurationOptions");

    PtzOptions result;
    if (const auto *spaces = options->Spaces)
    {
        for (const auto *space : spaces->ContinuousPanTiltVelocitySpace)
        {
            if (!space || !space->XRange || !space->YRange)
                continue;
            VelocitySpace item;
            item.uri = QString::fromStdString(space->URI);
            item.xRange = {space->XRange->Min, space->XRange->Max};
            item.yRange = qMakePair(space->YRange->Min, space->YRange->Max);
            qCDebug(ptzLog) << "ContinuousPanTilt:" << item.uri << "X:" << item.xRange
                            << "Y:" << *item.yRange;
            result.panTilt.append(item);
        }
        for (const auto *space : spaces->ContinuousZoomVelocitySpace)
        {
            if (!space || !space->XRange)
                continue;
            VelocitySpace item;
            item.uri = QString::fromStdString(space->URI);
            item.xRange = {space->XRange->Min, space->XRange->Max};
            qCDebug(ptzLog) << "ContinuousZoom:" << item.uri << "X:" << item.xRange;
            result.zoom.append(item);
        }
    }
    if (options->PTZTimeout)
    {
        result.minimumTimeout = QString::fromStdString(options->PTZTimeout->Min);
        result.maximumTimeout = QString::fromStdString(options->PTZTimeout->Max);
        qCDebug(ptzLog) << "PTZTimeout:" << result.minimumTimeout << result.maximumTimeout;
    }
    return result;
}

Result<PtzNode> PtzClient::getNode(const QString &nodeToken) const
{
    const auto url = m_endpoint.toEncoded();
    PTZBindingProxy proxy(url.constData());
    _tptz__GetNode request{};
    _tptz__GetNodeResponse response{};
    request.NodeToken = nodeToken.toStdString();
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "GetNode", [&] {
        return proxy.GetNode(&request, response);
    });
    if (!status.success)
        return status;
    const auto *node = response.PTZNode;
    if (!node)
        return Status::failure("Missing PTZNode");

    PtzNode result;
    result.token = QString::fromStdString(node->token);
    if (node->Name)
        result.name = QString::fromStdString(*node->Name);
    result.maximumNumberOfPresets = node->MaximumNumberOfPresets;
    result.homeSupported = node->HomeSupported;
    if (node->FixedHomePosition)
        result.fixedHomePosition = *node->FixedHomePosition;
    qCDebug(ptzLog) << "Node:" << result.token << result.name
                    << "MaximumNumberOfPresets:" << result.maximumNumberOfPresets
                    << "HomeSupported:" << result.homeSupported;
    if (result.fixedHomePosition)
        qCDebug(ptzLog) << "FixedHomePosition:" << *result.fixedHomePosition;
    return result;
}

Result<> PtzClient::continuousMove(const QString &profileToken, float x, float y) const
{
    const auto url = m_endpoint.toEncoded();
    PTZBindingProxy proxy(url.constData());
    _tptz__ContinuousMove request{};
    _tptz__ContinuousMoveResponse response{};
    tt__Vector2D panTilt{};
    panTilt.x = x;
    panTilt.y = y;
    tt__PTZSpeed velocity{};
    velocity.PanTilt = &panTilt;
    std::string timeout = "PT3S";
    request.ProfileToken = profileToken.toStdString();
    request.Velocity = &velocity;
    request.Timeout = &timeout;
    qCDebug(ptzLog) << "ContinuousMove:" << profileToken << x << y << "PT3S";
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "ContinuousMove", [&] {
        return proxy.ContinuousMove(&request, response);
    });
    return status;
}

Result<> PtzClient::stop(const QString &profileToken) const
{
    const auto url = m_endpoint.toEncoded();
    PTZBindingProxy proxy(url.constData());
    _tptz__Stop request{};
    _tptz__StopResponse response{};
    bool panTilt = true;
    bool zoom = true;
    request.ProfileToken = profileToken.toStdString();
    request.PanTilt = &panTilt;
    request.Zoom = &zoom;
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "Stop", [&] {
        return proxy.Stop(&request, response);
    });
    return status;
}

Result<> PtzClient::gotoHomePosition(const QString &profileToken) const
{
    const auto url = m_endpoint.toEncoded();
    PTZBindingProxy proxy(url.constData());
    _tptz__GotoHomePosition request{};
    _tptz__GotoHomePositionResponse response{};
    request.ProfileToken = profileToken.toStdString();
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "GotoHomePosition", [&] {
        return proxy.GotoHomePosition(&request, response);
    });
    return status;
}

} // namespace QtOnvif
