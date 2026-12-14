// layer_parse_io_l2.hpp —— gen_api_docs 层号表解析回归夹具
//
// 本夹具故意在注释里保留 `io(L2)` 这种带右括号的层号写法，用来回归
// “解析 TERMCHART_MODULE_LAYERS 时被注释里的右括号截断”的旧 bug。
#ifndef TERMCHART_TESTS_FIXTURES_LAYER_PARSE_IO_L2_HPP
#define TERMCHART_TESTS_FIXTURES_LAYER_PARSE_IO_L2_HPP

namespace termchart::fixtures {

/// \brief io(L2) 层回归夹具占位函数。
inline int layer_parse_fixture() noexcept;

}  // namespace termchart::fixtures

#endif  // TERMCHART_TESTS_FIXTURES_LAYER_PARSE_IO_L2_HPP
