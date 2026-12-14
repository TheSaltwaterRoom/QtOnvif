# 五个示例共用一份配置读取代码。将它编译成小型静态库，避免每个示例重复编译。
# INI 文件由示例负责读取，QtOnvif 库本身只接收 CameraConfig。
add_library(example_config STATIC ConfigLoader.cpp)

# PROJECT_SOURCE_DIR 指向包含 project(QtOnvif ...) 的目录，即 QtOnvif 项目根目录。
# 编译时只将默认路径定义为字符串宏，用户名和密码仍在运行时从 INI 文件读取。
# 因此从 build 下运行也能找到配置。手动传入 --config 时优先使用指定文件。
target_compile_definitions(example_config PRIVATE
    QTONVIF_DEFAULT_CONFIG="${PROJECT_SOURCE_DIR}/config/camera.ini")

# PUBLIC 让链接 example_config 的示例也能使用 QtOnvif 的头文件和库。
target_link_libraries(example_config PUBLIC QtOnvif)

# 每轮循环创建一个可独立运行的程序，每个源文件都有自己的 main()。
# 例如 name 为 device 时，用 device.cpp 构建 example_device，
# 在 Qt Creator 的运行目标列表中选择它即可测试设备管理接口。
foreach(name IN ITEMS discovery device media snapshot ptz)
    add_executable(example_${name} ${name}.cpp)
    target_link_libraries(example_${name} PRIVATE example_config)
endforeach()
