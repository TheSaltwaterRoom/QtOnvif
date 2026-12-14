#include <QThread>
#include "ConfigLoader.h"
#include <QtOnvif/Camera.h>
#include <QCoreApplication>
#include <QDebug>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto settings = loadSettings(app.arguments());
    if (!check(settings))
        return 1;
    QtOnvif::Camera camera(settings.data.camera);
    if (!check(camera.initialize()))
        return 1;
    auto *media = camera.media();
    if (!media)
        return fail("Media v1 service unavailable");
    const auto profiles = media->getProfiles();
    if (!check(profiles))
        return 1;
    auto *ptz = camera.ptz();
    if (!ptz)
        return fail("PTZ service unavailable");

    const auto args = app.arguments();
    for (const auto &profile : profiles.data)
    {
        if (profile.ptzConfigurationToken.isEmpty() || profile.ptzNodeToken.isEmpty())
            continue;
        qInfo() << "Profile:" << profile.token << "Configuration:" << profile.ptzConfigurationToken
                << "Node:" << profile.ptzNodeToken;
        if (args.contains("--stop"))
            return check(ptz->stop(profile.token)) ? 0 : 1;
        if (!check(ptz->getConfigurationOptions(profile.ptzConfigurationToken))
            || !check(ptz->getNode(profile.ptzNodeToken)))
            return 1;

        if (args.contains("--home"))
            return check(ptz->gotoHomePosition(profile.token)) ? 0 : 1;
        if (args.contains("--move"))
        {
            const QPair<float, float> directions[] = {
                {0, 0.6f}, {0, -0.6f}, {-0.6f, 0}, {0.6f, 0}
            };
            bool ok = true;
            for (const auto &direction : directions)
            {
                if (!check(ptz->continuousMove(profile.token, direction.first, direction.second)))
                {
                    ok = false;
                    break;
                }
                QThread::msleep(5000);
            }
            return check(ptz->stop(profile.token)) && ok ? 0 : 1;
        }
        return 0;
    }
    return fail("No profile with PTZ configuration");
}
