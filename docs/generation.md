# 重新生成 gSOAP 接口

普通构建直接使用 generated 中的源码。仅在需要更新协议或重新生成绑定时才运行脚本。以下命令在 Windows PowerShell 7 中从项目根目录执行。

## 完整生成（需要联网）

项目已包含 [ONVIF Specs 26.06](../third_party/specs-26.06/README.md)。安装 MSYS2 UCRT64 的 `mingw-w64-ucrt-x86_64-gsoap` 包后，先预览生成结果。

```powershell
.\tools\generate.ps1 -Preview
```

脚本在 build 下创建独立目录，预览模式会打印并保留该目录，不覆盖 generated。确认无误后执行完整生成。执行前请保存对生成文件的手动修改。

```powershell
.\tools\generate.ps1
```

1. MSYS2 的 wsdl2h 读取 third_party/specs-26.06/wsdl 下的 ver10/device/wsdl/devicemgmt.wsdl、ver10/media/wsdl/media.wsdl、ver20/ptz/wsdl/ptz.wsdl，并使用内置 gSOAP 的 WS/typemap.dat 生成 onvif.h。工具默认目录为 `C:\msys64\ucrt64\bin`，可用 `-MsysBin` 指向其他安装位置。
2. 规范引用的 b-2.xsd、bf-2.xsd 和 t-1.xsd 由 wsdl2h 在线读取，不随项目分发。MSYS2 版支持 OASIS 的 HTTPS 重定向。脚本自动在 wsa5.h 后补入 wsdd5.h。
3. 内置 soapcpp2 使用 `-j -C -L -x` 生成四组 C++ 客户端 Proxy、序列化代码和命名空间表。脚本检查关键输出后更新 generated。使用 `-GsoapRoot` 可指定其他含 bin/win64 和 import 的 gSOAP 目录。

## 离线重建 Proxy

已有 generated/onvif.h 时可跳过 wsdl2h，不需要 MSYS2 或网络。该方式不会读取 WSDL 的改动，可与 -Preview 组合。

```powershell
.\tools\generate.ps1 -ProxyOnly
```

## 扩展服务

向 tools/generate.ps1 的 $inputs 数组加入新 WSDL，保留原有输入。先预览并检查生成结果，再执行完整生成。将新 Proxy 的 .cpp 加入根 CMakeLists.txt 的 onvif_generated 目标，完成服务类、示例和测试。
