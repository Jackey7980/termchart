// test_xml.cpp —— L2 公共 XML 解析器单测（io/xml.hpp）
#include <doctest.h>

#include <cstddef>
#include <string>
#include <string_view>

#include "termchart/core/error.hpp"
#include "termchart/io/xml.hpp"

using termchart::ErrorCode;
using termchart::io::XmlNode;
using termchart::io::parse_xml;
using termchart::io::xml_decode_entities;

TEST_SUITE("io/xml") {
TEST_CASE("元素、属性、文本与子节点查询") {
    const auto root = parse_xml(
        "<root a=\"1\" b='2'>lead<child x=\"y\"/>middle<child z=\"w\">inner</child></root>");
    REQUIRE(root.has_value());
    CHECK(root->name == "root");
    CHECK(root->attrs.size() == 2);
    REQUIRE(root->attribute("a") != nullptr);
    CHECK(*root->attribute("a") == "1");
    REQUIRE(root->attribute("b") != nullptr);
    CHECK(*root->attribute("b") == "2");
    CHECK(root->attribute("missing") == nullptr);
    // 直接文本按出现顺序拼接，不含子元素内部文本
    CHECK(root->text == "leadmiddle");
    REQUIRE(root->children.size() == 2);
    const XmlNode* first = root->child("child");
    REQUIRE(first != nullptr);
    CHECK(first->name == "child");
    REQUIRE(first->attribute("x") != nullptr);
    CHECK(*first->attribute("x") == "y");
    CHECK(first->children.empty());
    const auto named = root->children_named("child");
    CHECK(named.size() == 2);
    CHECK(named[1]->text == "inner");
    CHECK(root->child("nope") == nullptr);
    CHECK(root->children_named("nope").empty());
}

TEST_CASE("实体、CDATA、注释与处理指令") {
    const auto doc = parse_xml(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?><!-- top -->"
        "<p t=\"a&amp;b&#65;&#x42;\"><!-- c -->x &lt; y<![CDATA[ <raw & ]]> tail<?pi ?></p>");
    REQUIRE(doc.has_value());
    CHECK(doc->name == "p");
    REQUIRE(doc->attribute("t") != nullptr);
    CHECK(*doc->attribute("t") == "a&bAB");
    CHECK(doc->text == "x < y <raw &  tail");
}

TEST_CASE("DOCTYPE、BOM 与嵌套 plist 结构") {
    const std::string body =
        "\xEF\xBB\xBF"
        "<?xml version=\"1.0\"?>"
        "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
        "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\" [ <!ENTITY x \"y\"> ]>"
        "<plist version=\"1.0\"><dict>"
        "<key>name</key><string>demo</string>"
        "<key>count</key><integer>3</integer>"
        "</dict></plist>";
    const auto doc = parse_xml(body);
    REQUIRE(doc.has_value());
    CHECK(doc->name == "plist");
    const XmlNode* dict = doc->child("dict");
    REQUIRE(dict != nullptr);
    REQUIRE(dict->children.size() == 4);
    CHECK(dict->children[0].name == "key");
    CHECK(dict->children[0].text == "name");
    CHECK(dict->children[1].name == "string");
    CHECK(dict->children[1].text == "demo");
}

TEST_CASE("格式错误返回 ParseError") {
    const char* bad_docs[] = {
        "",
        "   ",
        "text<a/>",
        "<a>",
        "<a></b>",
        "<a><b></a>",
        "<a x=1/>",
        "<a x=\"1/>",
        "<a x='1' y=2/>",
        "<a/>junk",
        "<a x=\"1\" x=\"2\"",
        "<a>&unknown;</b>",
        "<!-- unterminated",
    };
    for (const char* bad : bad_docs) {
        const auto r = parse_xml(std::string_view(bad));
        CHECK_FALSE(r.has_value());
        if (!r.has_value()) CHECK(r.error() == ErrorCode::ParseError);
    }
}

TEST_CASE("嵌套深度上限") {
    std::string deep;
    for (int i = 0; i < 70; ++i) deep += "<a>";
    for (int i = 0; i < 70; ++i) deep += "</a>";
    CHECK_FALSE(parse_xml(deep).has_value());

    std::string ok;
    for (int i = 0; i < 20; ++i) ok += "<a>";
    for (int i = 0; i < 20; ++i) ok += "</a>";
    CHECK(parse_xml(ok).has_value());
}

TEST_CASE("实体解码边界") {
    CHECK(xml_decode_entities("&amp;&lt;&gt;&quot;&apos;") == "&<>\"'");
    CHECK(xml_decode_entities("&#65;&#x42;&#X43;") == "ABC");
    CHECK(xml_decode_entities("&#255;") == "\xC3\xBF");
    CHECK(xml_decode_entities("&#x1F600;") == "\xF0\x9F\x98\x80");
    CHECK(xml_decode_entities("a&b") == "a&b");          // 无分号原样
    CHECK(xml_decode_entities("&bogus;") == "&bogus;");  // 未知实体原样
    CHECK(xml_decode_entities("&#0;") == "&#0;");        // 非法码点原样
    CHECK(xml_decode_entities("&#x110000;") == "&#x110000;");
    CHECK(xml_decode_entities("plain") == "plain");
}

}  // TEST_SUITE
