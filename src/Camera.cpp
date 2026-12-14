#include <QtOnvif/Camera.h>

namespace QtOnvif {

Result<> Camera::initialize()
{
    m_media.reset();
    m_ptz.reset();
    m_services.clear();

    const auto result = m_device.getServices();
    if (!result.success)
        return Status::failure(result.errorMessage, result.errorCode);

    m_services = result.data;
    for (const auto &service : m_services)
    {
        if (service.namespaceUri == "http://www.onvif.org/ver10/media/wsdl")
            m_media = std::make_unique<MediaClient>(m_config, service.xaddr);
        else if (service.namespaceUri == "http://www.onvif.org/ver20/ptz/wsdl")
            m_ptz = std::make_unique<PtzClient>(m_config, service.xaddr);
    }
    return {};
}

} // namespace QtOnvif
