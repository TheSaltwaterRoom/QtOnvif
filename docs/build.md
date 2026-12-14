# 构建 QtOnvif

## 依赖

开发机提供 Qt 6.5 以上的 Core 和 Network、编译器、CMake 3.21 以上和 Perl。无需 vcpkg 工具链。请使用独立的单配置构建目录，Debug 和 Release 不共用缓存。

- gSOAP 2.8.147 从 third_party/gsoap-2.8 直接编译所需的运行时和插件。
- zlib 1.4 通过 add_subdirectory 构建静态库。
- OpenSSL 3.5.10 通过 CMake ExternalProject 校验本地压缩包的 SHA-256，在构建目录的 openssl 子目录解压并编译静态库。构建关闭汇编优化以免依赖 NASM，不生成命令行工具、文档或上游测试。首次编译需要较长时间，日志位于 qtonvif_openssl-prefix/src/qtonvif_openssl-stamp。切换工具链或依赖版本时使用新构建目录。

## Windows 与 Qt Creator

准备 MSVC x64 桌面开发工具、Windows SDK、Qt MSVC x64 套件及原生 Windows Perl（例如 Strawberry Perl）。OpenSSL 使用 nmake，找到 jom 后会并行编译。Git 自带的 MSYS Perl 不适用于此配置。

打开根 CMakeLists.txt，选择 MSVC x64 Kit 和新构建目录，移除旧的 CMAKE_TOOLCHAIN_FILE 及 VCPKG_* 参数。Perl 可以放在 PATH 中，或在初始配置中将 QTONVIF_PERL 设为 perl.exe 的完整路径。项目也会查找 tools/perl/bin/perl.exe，该目录只在本地使用，不随 Git 分发。选择 example_media 等目标，将运行工作目录设为项目根目录或使用 --config 指定 INI。

## Windows 命令行

在 x64 Native Tools 环境中启动 PowerShell，将 QTDIR 指向 Qt 套件目录并准备 Ninja。

```powershell
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_PREFIX_PATH=$env:QTDIR"
```

`-S` 指定源码目录，`-B` 指定构建目录，`-G` 选择生成器，`CMAKE_PREFIX_PATH` 指向 Qt。只构建库可追加 `-DQTONVIF_BUILD_EXAMPLES=OFF`。

```powershell
cmake --build build/debug --parallel 4
```

## Linux（待实机验证）

准备 C/C++ 编译器、GNU Make、CMake、Perl 和 Qt 6 开发包。OpenSSL 的 Configure 会检测本机平台。以下命令用于原生编译。

```sh
cmake -S . -B build/linux -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
```

```sh
cmake --build build/linux --parallel 4
```

## 运行和日志

仅在首次配置时复制模板，保留已有配置。

```powershell
if (!(Test-Path config/camera.ini)) { Copy-Item config/camera.example.ini config/camera.ini }
```

编辑 INI 后运行。三个超时值单位为秒，须为正整数。INI 按 QSettings 规则解析，含逗号或分号的值建议加双引号。

```powershell
$env:PATH = "$env:QTDIR\bin;$env:PATH"
$env:QT_FORCE_STDERR_LOGGING = "1"
.\build\debug\examples\example_device.exe --config .\config\camera.ini
```

日志类别为 qtonvif.soap、qtonvif.discovery、qtonvif.device、qtonvif.media、qtonvif.ptz。详细输出包含请求状态、Digest 重试结果和解析后的字段。可用 Qt 日志规则过滤，例如 `$env:QT_LOGGING_RULES = "qtonvif.soap.debug=false"`。

## 无摄像机测试

使用 Python 3.10 以上，无需安装 Python 包。将 Qt bin 放入 PATH，传入生成示例程序的目录。多配置生成器可能需要追加 Debug 或 Release 子目录。

```powershell
python tests/smoke.py build/debug/examples
```

HTTP 模拟设备验证 Digest 摘要、服务地址、媒体与 PTZ 令牌、错误凭据和缺少 PTZ 的情况。抓图测试只使用 JPEG 边界标记，验证数据写盘，不验证图像解码。

```powershell
python tests/discovery.py build/debug/examples
```

UDP 测试在回环接口加入发现组，使用端口 3702，回复两台模拟设备和一条重复记录。运行环境需支持回环组播。两项测试都用临时配置，不读取个人设备密码。
