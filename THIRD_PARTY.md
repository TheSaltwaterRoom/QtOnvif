# 第三方组件与发布说明

| 位置 | 来源及说明 |
| --- | --- |
| third_party/gsoap-2.8 | gSOAP 2.8.147 开发包，含生成工具、导入头、插件、示例和文档，排除 autom4te.cache。示例自带的证书和密钥只用于示范，不用于本库的连接 |
| third_party/specs-26.06 | [ONVIF Specs 26.06](https://github.com/onvif/specs/releases/tag/26.06) 原始规范，保留上游 [LICENSE.md](third_party/specs-26.06/LICENSE.md) 和文件声明 |
| generated | wsdl2h 和 soapcpp2 2.8.147 生成的 ONVIF 接口、序列化源码和 Proxy |
| third_party/openssl-3.5.10.tar.gz | [OpenSSL 3.5.10](https://github.com/openssl/openssl/tree/openssl-3.5.10) 原始源码包，[Apache-2.0](third_party/openssl-LICENSE.txt)。Windows 构建时调整临时 Makefile 的 MSVC 运行库选项 |
| third_party/zlib-1.4 | [zlib 1.4](https://github.com/madler/zlib/tree/v1.4) 源码，[许可文本](third_party/zlib-1.4/LICENSE)。调整忽略规则以保留源码包的 zconf.h 和 Makefile |
| 本机提供 | Qt 6 Core、Network、Perl、CMake 和编译工具 |

请阅读随附的 [gSOAP 许可说明](third_party/gsoap-2.8/LICENSE.txt)、[GPL v2 文本](third_party/gsoap-2.8/GPLv2_license.txt)、[gSOAP Public License](third_party/gsoap-2.8/license.pdf) 和各生成文件头。生成文件头声明 GPL 以及 OpenSSL 例外。运行时与生成代码的许可范围有区别。

当前没有替项目作者选定自有源码的许可证。公开发布前请确认整个项目的授权方案，分发二进制时还应核对实际链接的 Qt、OpenSSL、zlib 等组件的许可要求。

## 首次提交前

以包含本 README 和 CMakeLists.txt 的 QtOnvif 目录作为仓库根目录。仅提交示例配置 config/camera.example.ini。构建目录、Qt Creator 本机设置、INI 和抓图已设置忽略。检查 Git 暂存清单中没有真实配置、日志、截图、可执行文件或本机路径。已纳入版本管理的文件不会因新增忽略规则而自动移除。
