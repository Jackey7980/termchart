# termchart

零强制依赖的 C++20 终端图表与图形库：在终端里画折线、柱状、散点、热力图、等高线，
也能画流程图、状态机、思维导图、组织架构图、地铁图和依赖图。没有 zlib、FreeType、Cairo 依赖。

![termchart dashboard](https://jackey7980.github.io/termchart/images/term_dashboard.png)

## 快速开始（CMake）

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target termchart_example_03_line_chart
./build/examples/03_line_chart
```

在 CMake 项目里引入：

```cmake
add_subdirectory(termchart)
target_link_libraries(my_app PRIVATE termchart::termchart)
```

`single_include/termchart.hpp` 是由 `include/` 聚合生成的单头声明入口，仍需链接 `termchart`
静态库（或自行编译 `src/` 下对应实现文件）；完整头文件树 + CMake 是推荐方式。

## 延伸阅读

- [完整文档与指南](https://jackey7980.github.io/termchart/)：30 秒上手、DSL、导出、绑定等
- [中文 README](https://github.com/Jackey7980/termchart/blob/master/README_zh.md) ·
  [English README](https://github.com/Jackey7980/termchart/blob/master/README.md)
- [GitHub 仓库](https://github.com/Jackey7980/termchart)
- 本页是 Doxygen 自动生成的符号级 API 参考；手写使用指南见文档站的
  [API 参考](https://jackey7980.github.io/termchart/reference/api.html)
