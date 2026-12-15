# QtOnvif

用 Qt 6 和 gSOAP 学习 ONVIF 客户端开发。项目提供一个同步 C++17 静态库和五个可独立运行的控制台示例，当前验证环境为 Windows x64、MSVC 和 Qt 6.8.3。

## 快速开始

1. 按 [构建指南](docs/build.md) 配置本机 Qt、CMake、编译器和 Perl。项目自带 ONVIF Specs 26.06 以及 gSOAP、OpenSSL 和 zlib 源码，普通构建无需 vcpkg、下载 WSDL 或联网获取第三方库。
2. 将 `config/camera.example.ini` 复制为 `config/camera.ini`，填入设备管理地址、用户名、密码。多网卡环境下将 `LocalIPv4` 设为**本机连接摄像机的网卡地址**。
3. 在 Qt Creator 选择示例目标，工作目录设为仓库根目录，或传入 `--config <INI路径>`。命令行示例见下表。

| 目标 | 默认行为 |
| --- | --- |
| example_discovery | 在指定网卡上发送 WS-Discovery Probe，接收约 3 秒并去重 |
| example_device | 查询时间、设备信息、能力及服务列表 |
| example_media | 枚举 Media v1 Profile，查询 RTSP 与抓图 URI |
| example_snapshot | 下载每个 Profile 的 JPEG 到当前目录的 snapshot_1.jpg、snapshot_2.jpg 等，同名文件会被替换 |
| example_ptz | 读取首个具备 PTZ 配置的 Profile，查询速度范围、超时和节点能力 |

在项目根目录按需执行，例如在 PowerShell 中运行以下命令。

```powershell
.\build\debug\examples\example_media.exe --config .\config\camera.ini
```

**会改变设备状态的选项**仅在显式传入时执行。设备示例的 `--set-time` 将设备切换到手动时间，写入电脑当前 UTC，默认时区 CST-8，关闭夏令时。PTZ 示例的 `--home` 回到原点，`--stop` 停止云台和变焦，`--move` 依次上、下、左、右移动，每次速度幅值 0.6、超时 PT3S、间隔 5 秒，最后发送 Stop。先检查设备报告的速度范围和周围环境。

## 在自己的项目中使用

```cmake
add_subdirectory(QtOnvif)
target_link_libraries(MyApp PRIVATE QtOnvif)
```

以下函数接收应用层准备好的配置。静态库不读取 INI。

```cpp
#include <QtOnvif/Camera.h>
#include <QDebug>

void listProfiles(const QtOnvif::CameraConfig &config)
{
    QtOnvif::Camera camera(config);
    const auto init = camera.initialize();
    if (!init.success) {
        qWarning() << init.errorMessage;
        return;
    }
    auto *media = camera.media();
    if (!media) {
        qWarning() << "Media v1 unavailable";
        return;
    }
    const auto profiles = media->getProfiles();
    if (!profiles.success) {
        qWarning() << profiles.errorMessage;
        return;
    }
    for (const auto &profile : profiles.data)
        qInfo() << profile.name << profile.token << profile.resolution;
}
```

## 目前的范围

- 同步调用会阻塞调用线程。抓图使用 Qt Network 和局部事件循环，需要 QCoreApplication。界面程序应在工作线程执行这些操作。
- SOAP 使用 HTTP 和 Digest 质询重试。暂未实现 HTTPS、WS-Security UsernameToken、Media2、RTSP 播放或事件订阅。
- 为避免将凭据发送到其他主机，SOAP 服务和抓图 URL 必须与 DeviceUrl 的主机一致，允许端口不同。设备返回另一网卡地址或域名时会拒绝请求。
- INI 为本地明文文件。请勿提交设备配置、真实截图、网络抓包或未核查的日志。日志会显示设备地址、序列号等信息。默认 URI 日志省略用户信息、查询串和片段，完整地址由 API 返回。

## 延伸阅读

- [构建、日志和回环测试](docs/build.md)
- [从设备发现到 PTZ 的调用流程](docs/architecture.md)
- [重新生成 gSOAP Proxy](docs/generation.md)
- [第三方组件与许可说明](THIRD_PARTY.md)

设计参考了 [libONVIF](https://github.com/Privatehive/libONVIF) 按服务组织客户端的方式。QtOnvif 对外提供 Qt 值类型，应用层无需包含 gSOAP 头文件。
