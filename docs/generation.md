# 重新生成 gSOAP 代码

正常编译直接使用 generated 中的源码。生成工具和 import 目录来自仓库中的 third_party/gsoap-2.8/gsoap。

## 从已有 onvif.h 生成

先备份有意修改过的生成文件。脚本在 generated 目录运行，会覆盖同名文件。在 Windows 项目根目录执行下列命令。

```powershell
.\tools\generate.ps1
```

脚本调用 soapcpp2。参数 `-j` 生成持有 soap 指针的 C++ Proxy，`-C` 只生成客户端，`-L` 跳过独立库文件，`-x` 省略 XML 示例，`-I` 指向 gSOAP import 目录。

预期生成 DeviceBindingProxy、MediaBindingProxy、PTZBindingProxy、wsddProxy 以及序列化、类型声明和 namespace 映射文件。WS-Discovery 使用 wsddProxy 的 send_Probe 和 recv_ProbeMatches，WS-Addressing 仍使用 wsaapi。这里没有链接旧版 soapClient.cpp 或 wsddapi.c。

## 扩展新的服务

现有 onvif.h 来源为 ONVIF specs-26.06 中的三份 WSDL。

- wsdl/ver10/device/wsdl/devicemgmt.wsdl
- wsdl/ver10/media/wsdl/media.wsdl
- wsdl/ver20/ptz/wsdl/ptz.wsdl

原始规范可从 [ONVIF specifications](https://github.com/onvif/specs) 获取。增加服务前请在独立目录使用 wsdl2h、WS/typemap.dat 和完整 WSDL 依赖生成候选头文件。注意保留 wsdd5.h 导入，检查命名空间、类型映射和主机绝对路径。仓库未记录最初 wsdl2h 的完整选项，当前脚本只复现从 onvif.h 到 Proxy 的步骤。

确认新头文件后再更新 generated/onvif.h 并执行脚本。将新增 Proxy 的 cpp 加到根 CMakeLists.txt 的 onvif_generated 目标，再完成服务类、示例和回环测试。
