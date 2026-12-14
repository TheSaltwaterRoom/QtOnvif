# 1. 配置工程
# zlib 使用 C 编译器，QtOnvif 和 gSOAP 使用 C++ 编译器。
cmake_minimum_required(VERSION 3.21)
project(QtOnvif LANGUAGES C CXX)

# Qt 由本机的 Qt Creator Kit 或 CMAKE_PREFIX_PATH 提供，最低版本为 6.5。
# REQUIRED 表示缺少 Core 或 Network 时，CMake 会在配置阶段停止。
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Network)

# include 在配置阶段执行这两个脚本，创建依赖目标，真正的编译发生在构建阶段。
# OpenSSL.cmake 查找 Perl，安排校验、解压并编译项目内的 OpenSSL 源码包。
# Zlib.cmake 载入 third_party/zlib-1.4 的构建规则，只生成静态库。
include(cmake/OpenSSL.cmake)
include(cmake/Zlib.cmake)

# 2. 编译 gSOAP 运行时
# OBJECT 表示只生成目标文件（Windows 为 .obj，Linux 为 .o），稍后合入 QtOnvif。
# stdsoap2 和 dom 处理 SOAP 通信与 XML，Namespaces.cpp 提供 XML 命名空间映射。
# httpda 和 smdevp 用于摘要认证和加密运算，threads 提供线程支持，
# wsaapi 负责 WS-Addressing 消息头，设备发现发送 Probe 时会用到它。
add_library(gsoap_runtime OBJECT
    third_party/gsoap-2.8/gsoap/stdsoap2.cpp third_party/gsoap-2.8/gsoap/dom.cpp
    third_party/gsoap-2.8/gsoap/plugin/httpda.c third_party/gsoap-2.8/gsoap/plugin/smdevp.c
    third_party/gsoap-2.8/gsoap/plugin/threads.c third_party/gsoap-2.8/gsoap/plugin/wsaapi.c
    src/Namespaces.cpp)

# 这四个插件虽然以 .c 结尾，但要与 C++ 版 gSOAP 一起编译。
# LANGUAGE CXX 只作用于这里列出的源文件，不影响 zlib 的 C 源文件。
set_source_files_properties(third_party/gsoap-2.8/gsoap/plugin/httpda.c third_party/gsoap-2.8/gsoap/plugin/smdevp.c
    third_party/gsoap-2.8/gsoap/plugin/threads.c third_party/gsoap-2.8/gsoap/plugin/wsaapi.c PROPERTIES LANGUAGE CXX)

# 3. 编译仓库中已有的 ONVIF 生成代码。日常构建不会执行 soapcpp2。
# soapC.cpp 在 C++ 数据与 XML 之间转换，四个 Proxy 分别处理
# 设备管理、媒体、云台和设备发现。更新协议时再运行 tools/generate.ps1。
add_library(onvif_generated OBJECT generated/soapC.cpp generated/soapDeviceBindingProxy.cpp
    generated/soapMediaBindingProxy.cpp generated/soapPTZBindingProxy.cpp generated/soapwsddProxy.cpp)

# 4. 生成对外提供的静态库 QtOnvif.lib 或 libQtOnvif.a。
# $<TARGET_OBJECTS:目标名> 将上面两组已编译的目标文件加入静态库，
# 再加上项目自己的 Camera、各服务客户端、设备发现和公共请求处理代码。
add_library(QtOnvif STATIC $<TARGET_OBJECTS:gsoap_runtime> $<TARGET_OBJECTS:onvif_generated>
    src/Camera.cpp src/DeviceClient.cpp src/MediaClient.cpp src/PtzClient.cpp
    src/Discovery.cpp src/SoapClient.cpp)

# 5. 三个目标分别编译自己的源文件，因此都要配置相同的头文件路径和 gSOAP 宏。
# 每轮循环将 ${target} 替换为一个目标名。PRIVATE 的编译设置只供该目标使用。
foreach(target IN ITEMS gsoap_runtime onvif_generated QtOnvif)
    target_include_directories(${target} PRIVATE generated third_party/gsoap-2.8/gsoap third_party/gsoap-2.8/gsoap/plugin)
    # 分别启用 OpenSSL、GZIP 和 XML DOM 支持，保持各处 gSOAP 类型定义一致。
    target_compile_definitions(${target} PRIVATE WITH_OPENSSL WITH_GZIP WITH_DOM)
    # 编译时获取依赖的头文件路径。最终链接可执行程序时，CMake 还会带上
    # OpenSSL 和 zlib 的静态库，它们的内容不会直接打包到 QtOnvif.lib 中。
    target_link_libraries(${target} PRIVATE qtonvif_ssl ZLIB::ZLIBSTATIC)
    if(MSVC)
        # /bigobj 容纳大型生成代码，/utf-8 指定源文件和执行字符集。
        target_compile_options(${target} PRIVATE /bigobj /utf-8)
    endif()
endforeach()

# 6. 配置使用 QtOnvif 的程序也需要满足的条件。
# PUBLIC 会将 include 目录、C++17 要求和 Qt Core 传给链接 QtOnvif 的目标。
# 例如示例可以直接包含 <QtOnvif/Camera.h>，并使用公开接口里的 QString。
# Qt Network 用于库内部的抓图下载和网络地址处理，因此标记为 PRIVATE。
target_include_directories(QtOnvif PUBLIC include)
target_compile_features(QtOnvif PUBLIC cxx_std_17)
target_link_libraries(QtOnvif PUBLIC Qt6::Core PRIVATE Qt6::Network)

# Windows 上额外链接 Winsock 和系统加密库，Linux 构建会跳过这一段。
if(WIN32)
    target_link_libraries(QtOnvif PRIVATE ws2_32 crypt32)
endif()

# 7. 单独打开本工程时默认构建示例，被其他工程通过 add_subdirectory 引入时默认关闭。
# 可用 -DQTONVIF_BUILD_EXAMPLES=ON 或 OFF 覆盖默认值。
# 开启后，CMake 会继续读取 examples/CMakeLists.txt。
option(QTONVIF_BUILD_EXAMPLES "Build synchronous examples" ${PROJECT_IS_TOP_LEVEL})
if(QTONVIF_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
