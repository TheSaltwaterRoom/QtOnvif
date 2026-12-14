#pragma once
#include "CameraConfig.h"
#include "Result.h"
#include <optional>

namespace QtOnvif {

struct PtzNode
{
    QString token, name;
    int maximumNumberOfPresets = 0;
    bool homeSupported = false;
    std::optional<bool> fixedHomePosition;
};

struct VelocitySpace
{
    QString uri;
    QPair<float, float> xRange;
    std::optional<QPair<float, float>> yRange;
};

struct PtzOptions
{
    QList<VelocitySpace> panTilt, zoom;
    QString minimumTimeout, maximumTimeout;
};

class PtzClient
{
public:
    PtzClient(const CameraConfig &config, const QUrl &endpoint)
        : m_config(config), m_endpoint(endpoint) {}
    Result<PtzOptions> getConfigurationOptions(const QString &configurationToken) const;
    Result<PtzNode> getNode(const QString &nodeToken) const;
    Result<> continuousMove(const QString &profileToken, float x, float y) const;
    Result<> stop(const QString &profileToken) const;
    Result<> gotoHomePosition(const QString &profileToken) const;

private:
    CameraConfig m_config;
    QUrl m_endpoint;
};

} // namespace QtOnvif
