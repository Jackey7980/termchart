# libs/capi/CMakeLists.txt —— termchart_capi 共享库（C ABI 适配层）
#
# 产出：termchart_capi 共享库，链接静态 termchart（故单 DLL 自包含，ctypes 直接加载）。
# 导出：tc_* 为 extern "C"，MinGW 自动导出，无需 declspec。
# 门控：仅当 TERMCHART_BUILD_CAPI=ON 时由顶层 CMakeLists add_subdirectory 进入。
#
# TERMCHART_BUILD_CAPI_GENERATED=ON 时，把生成面一并链进同一个共享库：Python /
# Rust / Java 三个桥的绑定都从这个库解析符号，"全连 CAPI"才是同一个 CAPI，
# 而不是每个桥再自己实现一遍。默认 OFF 时库里只有手写面。
set(_tc_capi_extra_src "")
if(TERMCHART_BUILD_CAPI_GENERATED)
    list(APPEND _tc_capi_extra_src src/capi_generated.cpp)
endif()
add_library(termchart_capi SHARED src/capi.cpp ${_tc_capi_extra_src})
add_library(termchart::capi ALIAS termchart_capi)

# 静态版：给进程内绑定（Python .pyd）用。同一份源码编两种形态，模型与行为完全一致；
# 静态链接让 wheel 里的扩展自包含，不必依赖运行时的 termchart_capi.dll。
add_library(termchart_capi_static STATIC src/capi.cpp ${_tc_capi_extra_src})
add_library(termchart::capi_static ALIAS termchart_capi_static)
target_include_directories(termchart_capi_static
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)
target_link_libraries(termchart_capi_static PRIVATE termchart::termchart)
if(WIN32)
    target_link_options(termchart_capi_static PRIVATE -static-libgcc -static-libstdc++)
endif()

target_include_directories(termchart_capi
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)

target_link_libraries(termchart_capi PRIVATE termchart::termchart)

# Windows 下静态链接 MinGW 运行时，使 DLL 自包含（与 pybind11 模块同策略）。
if(WIN32)
    target_link_options(termchart_capi PRIVATE -static-libgcc -static-libstdc++)
endif()

# 打包进 wheel / 安装：bindings/python 的 ctypes 包在运行时加载它。
install(TARGETS termchart_capi
        LIBRARY DESTINATION .
        RUNTIME DESTINATION .
        ARCHIVE DESTINATION .)

# 自动生成的全覆盖入口面（实验性，默认关）。
#
# 生成物为 libs/capi/{include,src}/capi_generated.*，由 tools/gen_capi.py 从公开
# 伞形头产出：每个非模板函数/方法/构造/析构各一个 tc_gen_* 入口，能映射的转调
# 真实实现，不能映射的显式返回 TC_ERR_UNSUPPORTED（绝不静默降级）。
#
# 默认关：那 1.8 万行里八成是桩，编进每个作业纯属浪费。开启时既并入上面的
# termchart_capi（供语言桥调用），也保留这个独立目标（CI 单独编译验证）。
if(TERMCHART_BUILD_CAPI_GENERATED)
    add_library(termchart_capi_generated STATIC src/capi_generated.cpp)
    add_library(termchart::capi_generated ALIAS termchart_capi_generated)
    target_include_directories(termchart_capi_generated
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>)
    target_link_libraries(termchart_capi_generated PRIVATE termchart::termchart)
endif()
