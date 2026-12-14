# 读代码的顺序

## 1. 单独发现设备

从 [Discovery.cpp](../src/Discovery.cpp) 开始。局域网发现不需要用户名或密码。示例读取本机 IPv4 地址，用 UDP 临时端口向 239.255.255.250:3702 发 Probe。wsaapi 填写 MessageID、To、Action，wsddProxy 发出请求并循环接收 ProbeMatches。发包显式指定 WS-Discovery 2005/04 Action，与 wsdd5.h 一致。

设备的 EndpointReference Address 通常是标识符，真正的 HTTP 服务地址在 XAddrs 中。程序忽略 RelatesTo 明确指向其他请求的消息，优先按设备标识去重，无标识时按地址列表去重。每轮接收后将字段复制为 Qt 值，再释放该轮 gSOAP 对象。没有回复时成功返回空列表。

## 2. 初始化单台摄像机

[Camera.cpp](../src/Camera.cpp) 用配置中的 DeviceUrl 创建 DeviceClient。初始化只负责 GetServices，按 Namespace 选择 Media v1 和 PTZ 的 XAddr。Media2 使用不同的命名空间，不能当作 Media v1 调用。

设备管理操作可直接通过 device() 使用。media() 和 ptz() 在初始化前或缺少对应服务时返回空指针。指针由 Camera 持有，重新初始化后须重新获取。Discovery 返回的地址不会自动触发带凭据的连接。

## 3. 跟踪一次 GetProfiles

1. [MediaClient.cpp](../src/MediaClient.cpp) 构造 MediaBindingProxy 和请求、响应对象。每次操作使用独立 Proxy。
2. [SoapClient.cpp](../src/SoapClient.cpp) 配置 Proxy 持有的 soap 上下文、超时和 http_da 插件。第一次请求若收到 401 且有认证域和 nonce，保存 Digest 参数后重试一次。失败返回 errorCode 和 errorMessage。
3. [soapMediaBindingProxy.h](../generated/soapMediaBindingProxy.h) 中的 GetProfiles 调用 send_GetProfiles 和 recv_GetProfiles，完成请求与响应。
4. 服务类复制所需字段到 QList<MediaProfile>。函数返回时 Proxy 释放上下文，调用者持有的 Qt 值仍然有效。

## 4. 将 Profile 连接到其他操作

| MediaProfile 字段 | 用途 |
| --- | --- |
| token | GetStreamUri、GetSnapshotUri、ContinuousMove、Stop、GotoHomePosition |
| ptzConfigurationToken | GetConfigurationOptions |
| ptzNodeToken | GetNode |
| videoSourceToken | 视频源标识 |
| videoEncoderToken | 视频编码配置标识 |

[PTZ 示例](../examples/ptz.cpp) 使用首个同时具备配置和节点令牌的 Profile。抓图包含两个网络操作，先通过 Media Proxy 取得 Snapshot URI，再用 Qt Network 下载 JPEG。RTSP 地址只用于返回给调用方，不在本库内开启播放。
