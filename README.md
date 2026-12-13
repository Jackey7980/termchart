<div align="center">

# termchart

**Beautiful charts that live in your terminal.**

Real plots — lines, bars, heatmaps, flowcharts, maps — drawn with braille and
half-block sub-pixels instead of hand-placed characters. Export the same chart
to PNG or SVG whenever you need a file.

[English](README.md) · [简体中文](README_zh.md)

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)](https://en.cppreference.com/w/cpp/20)
[![header-only](https://img.shields.io/badge/header--only-yes-brightgreen)](single_include/termchart.hpp)
[![no dependencies](https://img.shields.io/badge/dependencies-none-success)](CMakeLists.txt)
[![MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

</div>

<p align="center">
  <img src="docs/images/term_dashboard.png" width="49%" alt="Terminal dashboard: line, bars and heatmap">
  <img src="docs/images/term_contour.png" width="49%" alt="Contour plot in the terminal">
</p>
<p align="center">
  <img src="docs/images/term_showcase.png" width="49%" alt="Braille and half-block rendering">
  <img src="docs/images/term_metro_map.png" width="49%" alt="Metro map drawn in the terminal">
</p>
<p align="center">
  <img src="docs/images/sugiyama_dense.png" width="72%" alt="Layered graph layout: 70 nodes, 98 edges">
</p>

<p align="center"><sub>Every image above is real output of this library — nothing is a mockup.</sub></p>

## Why you'll like it

- **One line to your first chart.** No backend to configure, no font to find, no
  renderer to wire up. `plot(x, y)` and it's on screen.
- **It looks good.** Braille gives you 2×4 sub-pixels per character cell, so
  curves are smooth and dense instead of blocky.
- **Zero dependencies.** No zlib, no FreeType, no Cairo. PNG encoding, SVG
  output and the whole rendering pipeline ship inside the library.
- **Works everywhere.** True color when your terminal supports it, 256 colors or
  16 colors when it doesn't, plain text when you redirect to a file. It detects
  and adapts — you don't write fallback code.
- **The same data, three ways out.** Draw live in the terminal, export vector
  (SVG / HTML / Mermaid), or write a bitmap (PNG / GIF / WebP / JPEG).
- **Diagrams, not just charts.** Paste a Mermaid or Graphviz definition and get a
  flowchart, state machine, mind map, org chart or dependency graph in the
  terminal.
- **Use it from C++, Python, Rust or Java.** One C ABI underneath keeps every
  binding in sync.

## Quick start

```cpp
#include <vector>
#include "termchart/api/quick.hpp"

int main() {
    std::vector<double> x{0, 1, 2, 3, 4, 5};
    std::vector<double> y{1, 4, 2, 8, 5, 9};

    termchart::api::plot(x, y, {.title = "my first chart"});
}
```

That's it. `plot` picks the terminal size, the color depth and the character set
for you. `scatter` and `bar` work the same way.

Want a file instead of a screen? Turn the same terminal frame into a bitmap:

```cpp
#include <fstream>
#include "termchart/media/image/png_encode.hpp"
#include "termchart/gui/cells.hpp"            // render_cells_to_bitmap

auto bmp = termchart::gui::render_cells_to_bitmap(
    canvas.to_buffer(), {.cell_w = 6.0, .cell_h = 10.0});
std::ofstream("chart.png", std::ios::binary)
    << termchart::media::image::encode_png(bmp);
```

SVG works the same way through the vector backend — see
[`examples/34_export_svg.cpp`](examples/34_export_svg.cpp).

### Python

```python
import termchart as tc

print(tc.plot([0, 1, 2, 3], [1, 4, 2, 8]))          # right in your terminal
tc.save_png([0, 1, 2, 3], [1, 4, 2, 8], "out.png")  # or to a file
```

### Diagrams from text

```cpp
#include "termchart/dsl/mermaid.hpp"
#include "termchart/graph/diagrams/flowchart.hpp"

// Text -> syntax tree -> graph -> terminal. No layout code on your side.
auto ast   = termchart::dsl::parse_mermaid(R"(
flowchart LR
    A[Start] --> B{Ready?}
    B -->|yes| C[Ship it]
    B -->|no| A
)");
auto graph = termchart::dsl::to_graph(*ast);
termchart::graph::render_flowchart(*graph, canvas, {});
```

See [`examples/33_mermaid_flowchart.cpp`](examples/33_mermaid_flowchart.cpp) for
the complete program.

## Installation

### Single header (fastest)

Copy [`single_include/termchart.hpp`](single_include/termchart.hpp) into your
project and `#include` it. Nothing else to install.

### CMake

```cmake
include(FetchContent)
FetchContent_Declare(termchart
  GIT_REPOSITORY https://github.com/Jackey7980/termchart.git
  GIT_TAG master)
FetchContent_MakeAvailable(termchart)

target_link_libraries(my_app PRIVATE termchart::termchart)
```

Or build from source:

```bash
cmake --preset ninja
cmake --build --preset ninja
ctest --preset ninja
```

### Python

```bash
pip install ./bindings/python
```

## More examples

The `examples/` directory is a living gallery — every file is a runnable program:

| You want to… | Start with |
| --- | --- |
| Plot a line, bar or scatter chart | [`examples/03`](examples/), [`examples/59`](examples/59_quick_plot.cpp) |
| Draw a flowchart / mind map / org chart | `examples/14`, `examples/16` |
| Render a heatmap, contour or fractal | `examples/` gallery |
| Show an image in the terminal (sixel / kitty / half-block) | `examples/38` |
| Export PNG, SVG, HTML, Markdown or JSON | `examples/34`–`examples/36` |
| Build an interactive dashboard | `examples/30`, `examples/33` |
| Drive it from Python / Rust / Java | `bindings/` |

Run any of them right after building:

```bash
./build/ninja/examples/59_quick_plot
```

## Documentation

- **[Quick start in 30 seconds](docs/guide/quickstart_30s.md)**
- [Choosing the right chart](docs/guide/choosing_chart.md)
- [Theming and colors](docs/guide/theming.md)
- [Exporting to files](docs/guide/exporting.md)
- [Full documentation site](https://jackey7980.github.io/termchart/)
- [API reference](https://jackey7980.github.io/termchart/reference/api.html)
- [Header API reference (Doxygen)](https://jackey7980.github.io/termchart/api/index.html)

## License

MIT — see [LICENSE](LICENSE).
