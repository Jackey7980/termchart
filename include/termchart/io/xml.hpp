// io/xml.hpp —— 最小 XML 只读解析器（L2，供全库复用）
//
// 面向 plist / SVG / DOCX / XHTML 这类"读 XML 文档结构"的通用需求，提供
// 与载体无关的只读 DOM：元素名、属性、子元素与文本。字体层（UFO 的 glif /
// plist、SVG 表字形）、文档层、数据摄取层都复用这一份，不在各模块里另造。
//
// 覆盖范围（够用即可，不做完整 XML 规范）：
//   * 元素、自闭合元素、属性（单/双引号）、文本、注释、处理指令（<?xml?>）；
//   * DOCTYPE 声明（含内部子集 [...]，整体跳过，不做 DTD 校验）；
//   * CDATA 段（内容原样并入 text）与实体（&amp; &lt; &gt; &quot; &apos;、
//     &#x..; / &#..; 数字字符引用）；
//   * 输入可带 UTF-8 BOM；输出属性/文本已解码实体，按 UTF-8 存放。
// 明确不做：命名空间解析、DTD/外部实体（安全考虑一律不展开）、混合内容
// 顺序保真（元素间文本按出现顺序拼接进 text）、XPath。格式错误返回
// ErrorCode::ParseError，任何情况下不抛异常、不越界读。
#ifndef TERMCHART_IO_XML_HPP
#define TERMCHART_IO_XML_HPP

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::io {

/// XML 属性（保持文档出现顺序，实体在解析时已解码）。
using XmlAttribute = std::pair<std::string, std::string>;

/// 只读 XML 元素节点。
struct XmlNode {
    std::string name{};
    std::vector<XmlAttribute> attrs{};
    std::vector<XmlNode> children{};
    /// 直接文本内容（不含子元素内部文本）。
    std::string text{};

    /// 按属性名查找；不存在返回 nullptr。
    [[nodiscard]] const std::string* attribute(std::string_view key) const noexcept;
    /// 第一个同名子元素；不存在返回 nullptr。
    [[nodiscard]] const XmlNode* child(std::string_view key) const noexcept;
    /// 全部同名子元素（保持文档顺序）。
    [[nodiscard]] std::vector<const XmlNode*> children_named(std::string_view key) const;
};

/// 解析整份 XML 文档并返回根元素；格式错误返回 ErrorCode::ParseError。
[[nodiscard]] Result<XmlNode> parse_xml(std::string_view doc) noexcept;

/// 解码 XML 实体（含数字字符引用）；未知实体原样保留。
[[nodiscard]] std::string xml_decode_entities(std::string_view raw);

}  // namespace termchart::io

#endif  // TERMCHART_IO_XML_HPP
