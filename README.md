<div align="center">

# termchart

**Beautiful charts that live in your terminal.**

Real plots — lines, bars, scatter, heatmaps, contours, flowcharts, state machines,
mind maps, metro maps — rendered on a **pixel grid**, not hand-placed glyphs:
every curve, fill and axis is rasterized into pixels and mapped onto braille
(2×4) and half-block (1×2) sub-pixels per cell. Export the same chart to PNG or
SVG whenever you need a file.

[English](README.md) · [简体中文](README_zh.md)

[![CI](https://github.com/Jackey7980/termchart/actions/workflows/ci.yml/badge.svg)](https://github.com/Jackey7980/termchart/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)](https://en.cppreference.com/w/cpp/20)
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

### See the pixel grid

Real output of [`examples/59_quick_plot.cpp`](examples/59_quick_plot.cpp) (ANSI
colors stripped, unmodified glyphs):

```text
                       y = x^2 (quick::plot)
     60 ┤         ┆         ┆         ┆         ┆
     50 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄●┄┄┄┄┄
        │         ┆         ┆         ┆         ┆   ⣠⠞⠓
     40 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆⢀⡴⠛⠉┄┄┄┄┄┄┄
        │         ┆         ┆         ┆        ⣀●
     30 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄⣀⣴⠾⠉┆┄┄┄┄┄┄┄┄┄┄┄
  y  20 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄⣀⣤●┄┄┄┆┄┄┄┄┄┄┄┄┄┄┄
        │         ┆         ┆        ⣀●⠛⠉      ┆
     10 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄●⣴⠾⠉⠉┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┄┄
        │         ┆       ⣀⣀●⠶⠾⠛⠉⠉   ┆         ┆
      0 ┤┄┄┄┄┄┄┄┄┄●⠶⠶⠶●⠛⠉⠉⠉┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┄┄
        │         ┆         ┆         ┆         ┆
    -10 └─────────┴─────────┴─────────┴─────────┴──────────┴
        -2        0         2         4         6          8
                                 x
```

Each braille cell is a 2×4 sub-pixel grid and each `█` is a 1×2 half-block
sub-pixel grid. The smooth parabola comes from rasterizing the line into that
grid — not from choosing characters by hand.

## At a glance

The numbers below are computed from the source tree by `tools/gen_stats.py`;
CI re-runs the generator with `--check`, so they cannot drift from the code.

<!-- stats:start -->
| Metric | Value |
| --- | ---: |
| Source modules | 31 |
| Public headers | 801 |
| Library source files (`include/` + `src/`) | 1,312 |
| Example programs | 88 |
| Test sources | 256 |
| Test check / assertion call sites | 10,570 |
<!-- stats:end -->

## Why you'll like it

- **One line to your first chart.** No backend to configure, no font to find, no
  renderer to wire up. `plot(x, y)` and it's on screen.
- **It's a real renderer, not glyph placement.** Charts are rasterized on a pixel
  grid; braille gives each character cell 2×4 sub-pixels and half-blocks 1×2, so
  curves are smooth and filled bars are solid.
- **Zero dependencies.** No zlib, no FreeType, no Cairo. PNG encoding, SVG
  output and the whole rendering pipeline ship inside the library.
- **Works everywhere.** Braille by default, plain text only when you redirect to
  a file. True color when your terminal supports it, 256 colors or 16 colors when
  it doesn't — it detects and adapts, you don't write fallback code.
- **The same data, three ways out.** Draw live in the terminal, export vector
  (SVG) or structured HTML / JSON / Markdown / LaTeX, or write a bitmap
  (PNG / GIF / WebP / JPEG).
- **Diagrams, not just charts.** Paste a Mermaid (flowchart / state / class /
  sequence) or Graphviz DOT definition and let the layout engine render it in
  the terminal — or build flowcharts, state machines, mind maps, org charts,
  metro maps and dependency graphs directly from C++.
- **Use it from C++, Python, Rust or Java.** One C ABI underneath keeps every
  binding in sync.

## Quick start

One command — clone, build one demo target and see it render (Linux / macOS /
PowerShell 7). The first `cmake --preset ninja` configures the full library and
can take a minute or two; the demo target itself builds in seconds.

```bash
git clone https://github.com/Jackey7980/termchart.git && cd termchart && cmake --preset ninja && cmake --build --preset ninja --target 59_quick_plot && ./build/ninja/examples/59_quick_plot
```

Or write your own first chart:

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

### CMake (recommended)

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

### Single header bundle

[`single_include/termchart.hpp`](single_include/termchart.hpp) is generated from
the headers under `include/` (see `tools/gen_single_header.py`) and stays in sync
with them. It is a single-header *bundle*, not a header-only library: the
implementation still lives in `src/`, so link the `termchart` static/shared
library (or compile the matching translation units yourself) exactly as with the
modular headers. Use CMake above if you want per-module trimming or the source
layout.

### Python

```bash
pip install ./bindings/python
```

### Rust and Java

- Rust binding: [`bindings/rust`](bindings/rust/README.md) — two crates
  (`termchart-sys` + `termchart`); build the native C ABI first with
  `cmake -DTERMCHART_BUILD_CAPI=ON --target termchart_capi`, then point
  `TERMCHART_CAPI_DIR` at it and `cargo build --manifest-path bindings/rust/Cargo.toml`.
- Java binding: [`bindings/java`](bindings/java) — JNI bridge, picked up by CMake
  automatically when a JDK is present (tests bound `Termchart` / `Generated`).

## More examples

The `examples/` directory is a living gallery — every file is a runnable program;
see [`examples/README.md`](examples/README.md) for the full numbered index:

| You want to… | Start with |
| --- | --- |
| Plot a line, bar or scatter chart | [03](examples/03_line_chart.cpp), [04](examples/04_bar_chart.cpp), [59](examples/59_quick_plot.cpp) |
| Draw a flowchart / state machine / mind map | [14](examples/14_flowchart.cpp), [15](examples/15_state_machine.cpp), [16](examples/16_mindmap.cpp) |
| Render a heatmap, contour or fractal | [04](examples/04_heatmap.cpp), [43](examples/43_contour.cpp), [07](examples/07_fractal.cpp) |
| Show an image in the terminal (sixel / kitty / half-block) | [38](examples/38_image_sixel.cpp) |
| Export SVG / HTML / JSON / LaTeX / PNG / PDF | [34](examples/34_export_svg.cpp), [35](examples/35_export_html.cpp), [36](examples/36_export_json.cpp), [37](examples/37_export_latex.cpp), [55](examples/55_gui_scene_png.cpp), [70](examples/70_export_pdf.cpp) |
| Build an interactive dashboard | [06](examples/06_dashboard.cpp), [23](examples/23_multi_chart_dashboard.cpp), [41](examples/41_reactive_dashboard.cpp) |
| Drive it from Python / Rust / Java | [`bindings/python`](bindings/python), [`bindings/rust`](bindings/rust/README.md), [`bindings/java`](bindings/java) |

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
- [API guide](https://jackey7980.github.io/termchart/reference/api.html) — hand-written guide on *how* to use the API
- [Header API reference (Doxygen)](https://jackey7980.github.io/termchart/api/index.html) — auto-generated symbol-level reference on *what* exists

Dual API entries: `reference/api.html` is the curated usage guide; `api/index.html`
is the Doxygen symbol reference generated from the headers. Start with the guide,
jump to Doxygen when you need a signature or default.

Deep dive: [architecture overview](https://jackey7980.github.io/termchart/architecture.html) ·
[3D / 4D charts](https://jackey7980.github.io/termchart/guide/three_d.html)

## License

MIT — see [LICENSE](LICENSE).
