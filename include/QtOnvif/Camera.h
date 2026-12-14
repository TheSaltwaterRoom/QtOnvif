#pragma once
#include "DeviceClient.h"
#include "MediaClient.h"
#include "PtzClient.h"
#include <memory>

namespace QtOnvif {

class Camera
{
public:
    explicit Camera(const CameraConfig &config) : m_config(config), m_device(config) {}
    Result<> initialize();

    // Borrowed pointers. Reacquire after initialize().
    DeviceClient *device() { return &m_device; }
    MediaClient *media() { return m_media.get(); }
    PtzClient *ptz() { return m_ptz.get(); }
    const QList<Service> &services() const { return m_services; }

private:
    CameraConfig m_config;
    DeviceClient m_device;
    QList<Service> m_services;
    std::unique_ptr<MediaClient> m_media;
    std::unique_ptr<PtzClient> m_ptz;
};

} // namespace QtOnvif
