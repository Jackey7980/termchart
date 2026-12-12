// mesh_io.hpp —— 网格文件解析（OBJ / PLY / STL）与 OBJ 写出，header-only

//
// 输入一律是"整块字节"（std::string_view），不碰文件系统、不引 <fstream>：
// 读文件是调用方的事，库只负责把字节变成 Mesh。这样同一套解析器既能读磁盘，
// 也能读网络响应、内嵌资源和测试夹具。
//
// 支持范围（刻意收窄，超范围显式报错而不是猜）：
//   - OBJ：v / f（多边形扇形三角化）、负索引（相对当前顶点数）、# 注释、其余指令忽略；
//     vt / vn / 材质组不保留。
//   - PLY：format ascii 与 binary_little_endian，顶点含 float/double x/y/z，
//     面为 property list uchar int vertex_indices；其它属性按类型跳过。
//     binary_big_endian 不支持（返回错误）。
//   - STL：ASCII 与 binary 自动识别（先试二进制：文件长度 == 84 + 50·count 即判二进制）。
//     三角汤，顶点不焊接——需要拓扑就先 weld_vertices（见 mesh_repair.hpp）。
//
// 失败形态：返回 MeshLoad，error 为空即成功；解析中途失败返回已读到的部分网格 + 错误串。
#ifndef TERMCHART_MATH_MESH_MESH_IO_HPP
#define TERMCHART_MATH_MESH_MESH_IO_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/math/mesh/mesh_prim.hpp"

namespace termchart::math::mesh {

struct MeshLoad {
    Mesh mesh;
    std::string error;

    [[nodiscard]] bool ok() const noexcept { return error.empty(); }
};

namespace detail {

/// 逐 token 扫描器（OBJ / ASCII PLY 共用）。所有读取失败都只置位失败标记。
class TokenReader {
public:
    explicit TokenReader(std::string_view text) noexcept : text_(text) {}

    [[nodiscard]] bool eof() const noexcept { return pos_ >= text_.size(); }

    void skip_spaces() noexcept {
        while (pos_ < text_.size() &&
               (text_[pos_] == ' ' || text_[pos_] == '\t' || text_[pos_] == '\r' ||
                text_[pos_] == '\n' || text_[pos_] == ',')) {
            ++pos_;
        }
    }

    void skip_line() noexcept {
        while (pos_ < text_.size() && text_[pos_] != '\n') ++pos_;
        if (pos_ < text_.size()) ++pos_;
    }

    [[nodiscard]] std::string_view token() noexcept {
        skip_spaces();
        const std::size_t begin = pos_;
        while (pos_ < text_.size() && text_[pos_] != ' ' && text_[pos_] != '\t' &&
               text_[pos_] != '\r' && text_[pos_] != '\n') {
            ++pos_;
        }
        return text_.substr(begin, pos_ - begin);
    }

    /// 行内 token：只跳过空格/制表/逗号，遇到换行立即返回空串且**不跨行消费**。
    /// 用于"行尾不定长"的列表（如 OBJ 的 `f a b c ...`）——用 token() 会把下一行的
    /// 关键字当成列表元素吞掉，导致每隔一行丢一个面。
    [[nodiscard]] std::string_view token_on_line() noexcept {
        while (pos_ < text_.size() && (text_[pos_] == ' ' || text_[pos_] == '\t' ||
                                       text_[pos_] == '\r' || text_[pos_] == ',')) {
            ++pos_;
        }
        if (pos_ >= text_.size() || text_[pos_] == '\n') return {};
        const std::size_t begin = pos_;
        while (pos_ < text_.size() && text_[pos_] != ' ' && text_[pos_] != '\t' &&
               text_[pos_] != '\r' && text_[pos_] != '\n') {
            ++pos_;
        }
        return text_.substr(begin, pos_ - begin);
    }

    [[nodiscard]] std::string_view rest_of_line() noexcept {
        skip_spaces();
        const std::size_t begin = pos_;
        while (pos_ < text_.size() && text_[pos_] != '\n') ++pos_;
        return text_.substr(begin, pos_ - begin);
    }

    [[nodiscard]] bool read_double(double& out) noexcept {
        const std::string_view t = token();
        if (t.empty()) return false;
        // 不抛异常：strtod 需要 C 串，自己走 std::from_chars 不行（浮点支持看实现），
        // 用 strtod + 临时缓冲，长度受 token 限制，开销可忽略。
        std::string buffer(t);
        char* end = nullptr;
        const double value = std::strtod(buffer.c_str(), &end);
        if (end == buffer.c_str()) return false;
        out = value;
        return true;
    }

    [[nodiscard]] bool read_int(long& out) noexcept {
        const std::string_view t = token();
        if (t.empty()) return false;
        std::size_t i = 0;
        bool negative = false;
        if (t[0] == '+' || t[0] == '-') {
            negative = t[0] == '-';
            i = 1;
        }
        if (i >= t.size()) return false;
        long value = 0;
        for (; i < t.size(); ++i) {
            if (t[i] < '0' || t[i] > '9') return false;
            value = value * 10 + (t[i] - '0');
        }
        out = negative ? -value : value;
        return true;
    }

    /// 跳过当前行剩余内容。
    void consume_line() noexcept { skip_line(); }

    void set_position(std::size_t pos) noexcept { pos_ = pos; }
    [[nodiscard]] std::size_t position() const noexcept { return pos_; }

private:
    std::string_view text_;
    std::size_t pos_ = 0;
};

[[nodiscard]] inline std::uint32_t read_u32_le(const unsigned char* p) noexcept {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}

[[nodiscard]] inline float read_f32_le(const unsigned char* p) noexcept {
    const std::uint32_t bits = read_u32_le(p);
    float value = 0.0f;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

/// 三角化一个面：indices 至少 3 个，扇形拆分。
inline void append_fan(std::vector<std::uint32_t>& out,
                       const std::vector<std::uint32_t>& indices) {
    for (std::size_t i = 1; i + 1 < indices.size(); ++i) {
        out.push_back(indices[0]);
        out.push_back(indices[i]);
        out.push_back(indices[i + 1]);
    }
}

}  // namespace detail

// ---------------------------------------------------------------- OBJ

[[nodiscard]] inline MeshLoad load_obj(std::string_view text) {
    MeshLoad load;
    detail::TokenReader reader(text);
    std::vector<std::uint32_t> face_indices;

    while (!reader.eof()) {
        const std::string_view keyword = reader.token();
        if (keyword.empty()) {
            if (reader.eof()) break;
            continue;
        }
        if (keyword[0] == '#') {
            reader.skip_line();
            continue;
        }
        if (keyword == "v") {
            double x = 0.0, y = 0.0, z = 0.0;
            if (!reader.read_double(x) || !reader.read_double(y) || !reader.read_double(z)) {
                load.error = "OBJ: 顶点行缺少坐标";
                return load;
            }
            load.mesh.vertices.push_back({x, y, z});
            reader.skip_line();
            continue;
        }
        if (keyword == "f") {
            face_indices.clear();
            const std::size_t vertex_count = load.mesh.vertices.size();
            while (true) {
                const std::string_view element = reader.token_on_line();
                if (element.empty()) break;
                // 只取第一个 '/' 之前的部分（v/vt/vn → v）
                const std::size_t slash = element.find('/');
                const std::string_view index_text =
                    slash == std::string_view::npos ? element : element.substr(0, slash);
                if (index_text.empty()) break;
                std::size_t i = 0;
                bool negative = false;
                if (index_text[0] == '+' || index_text[0] == '-') {
                    negative = index_text[0] == '-';
                    i = 1;
                }
                long value = 0;
                bool digits = false;
                for (; i < index_text.size(); ++i) {
                    if (index_text[i] < '0' || index_text[i] > '9') {
                        digits = false;
                        break;
                    }
                    value = value * 10 + (index_text[i] - '0');
                    digits = true;
                }
                if (!digits) break;
                if (negative) value = static_cast<long>(vertex_count) + value;  // -1 = 当前最后一个
                else value -= 1;                                                // OBJ 是 1 基
                if (value < 0 || static_cast<std::size_t>(value) >= vertex_count) {
                    load.error = "OBJ: 面索引越界";
                    return load;
                }
                face_indices.push_back(static_cast<std::uint32_t>(value));
            }
            if (face_indices.size() >= 3) detail::append_fan(load.mesh.indices, face_indices);
            continue;
        }
        reader.skip_line();
    }
    return load;
}

[[nodiscard]] inline std::string write_obj(const Mesh& mesh) {
    std::string out;
    out.reserve(mesh.vertices.size() * 32 + mesh.indices.size() * 8);
    for (const auto& v : mesh.vertices) {
        out += "v ";
        out += std::to_string(v[0]);
        out += ' ';
        out += std::to_string(v[1]);
        out += ' ';
        out += std::to_string(v[2]);
        out += '\n';
    }
    for (std::size_t f = 0; f + 2 < mesh.indices.size(); f += 3) {
        out += "f ";
        out += std::to_string(mesh.indices[f] + 1);
        out += ' ';
        out += std::to_string(mesh.indices[f + 1] + 1);
        out += ' ';
        out += std::to_string(mesh.indices[f + 2] + 1);
        out += '\n';
    }
    return out;
}

// ---------------------------------------------------------------- PLY

[[nodiscard]] inline MeshLoad load_ply(std::string_view text) {
    MeshLoad load;
    enum class Format { ascii, binary_le, unsupported } format = Format::unsupported;

    struct Property {
        std::string name;
        std::string type;       // char/uchar/short/ushort/int/uint/float/double
        std::string count_type; // 非空表示 list
    };
    struct Element {
        std::string name;
        std::size_t count = 0;
        std::vector<Property> properties;
    };
    std::vector<Element> elements;

    detail::TokenReader reader(text);
    if (reader.token() != "ply") {
        load.error = "PLY: 缺少 ply 魔数";
        return load;
    }
    bool header_done = false;
    while (!reader.eof()) {
        const std::string_view keyword = reader.token();
        if (keyword.empty()) break;
        if (keyword == "comment" || keyword == "obj_info") {
            reader.skip_line();
        } else if (keyword == "format") {
            const std::string_view name = reader.token();
            if (name == "ascii") format = Format::ascii;
            else if (name == "binary_little_endian") format = Format::binary_le;
            else format = Format::unsupported;
            reader.skip_line();
        } else if (keyword == "element") {
            Element element;
            std::string_view name = reader.token();
            element.name = std::string(name);
            long count = 0;
            if (!reader.read_int(count) || count < 0) {
                load.error = "PLY: element 缺少数量";
                return load;
            }
            element.count = static_cast<std::size_t>(count);
            elements.push_back(std::move(element));
            reader.skip_line();
        } else if (keyword == "property") {
            if (elements.empty()) {
                load.error = "PLY: property 出现在 element 之前";
                return load;
            }
            Property property;
            std::string_view first = reader.token();
            if (first == "list") {
                property.count_type = std::string(reader.token());
                property.type = std::string(reader.token());
                property.name = std::string(reader.token());
            } else {
                property.type = std::string(first);
                property.name = std::string(reader.token());
            }
            elements.back().properties.push_back(std::move(property));
            reader.skip_line();
        } else if (keyword == "end_header") {
            reader.skip_line();
            header_done = true;
            break;
        } else {
            reader.skip_line();
        }
    }
    if (!header_done) {
        load.error = "PLY: 头部没有 end_header";
        return load;
    }
    if (format == Format::unsupported) {
        load.error = "PLY: 只支持 ascii / binary_little_endian";
        return load;
    }

    // 按类型取大小与读值（binary 用）
    auto type_size = [](const std::string& type) -> std::size_t {
        if (type == "char" || type == "uchar" || type == "int8" || type == "uint8") return 1;
        if (type == "short" || type == "ushort" || type == "int16" || type == "uint16") return 2;
        if (type == "int" || type == "uint" || type == "int32" || type == "uint32") return 4;
        if (type == "float" || type == "float32") return 4;
        if (type == "double" || type == "float64") return 8;
        return 0;
    };
    auto read_scalar_ascii = [&](const std::string& type, double& out) -> bool {
        if (type == "float" || type == "double" || type == "float32" || type == "float64") {
            return reader.read_double(out);
        }
        long value = 0;
        if (!reader.read_int(value)) return false;
        out = static_cast<double>(value);
        return true;
    };

    std::size_t binary_pos = reader.position();
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(text.data());
    const std::size_t total = text.size();
    auto read_scalar_binary = [&](const std::string& type, double& out) -> bool {
        const std::size_t size = type_size(type);
        if (size == 0 || binary_pos + size > total) return false;
        const unsigned char* p = bytes + binary_pos;
        if (type == "float" || type == "float32") {
            out = static_cast<double>(detail::read_f32_le(p));
        } else if (type == "double" || type == "float64") {
            std::uint64_t bits = 0;
            for (int i = 7; i >= 0; --i) bits = (bits << 8) | p[i];
            double value = 0.0;
            std::memcpy(&value, &bits, sizeof(value));
            out = value;
        } else if (size == 1) {
            out = static_cast<double>(p[0]);
        } else if (size == 2) {
            out = static_cast<double>(static_cast<std::uint16_t>(p[0] | (p[1] << 8)));
        } else {
            out = static_cast<double>(detail::read_u32_le(p));
        }
        binary_pos += size;
        return true;
    };

    for (const Element& element : elements) {
        if (element.name == "vertex") {
            load.mesh.vertices.reserve(element.count);
            for (std::size_t i = 0; i < element.count; ++i) {
                double x = 0.0, y = 0.0, z = 0.0;
                for (const Property& property : element.properties) {
                    if (!property.count_type.empty()) {
                        load.error = "PLY: 顶点属性里出现 list";
                        return load;
                    }
                    double value = 0.0;
                    const bool got = format == Format::ascii
                                         ? read_scalar_ascii(property.type, value)
                                         : read_scalar_binary(property.type, value);
                    if (!got) {
                        load.error = "PLY: 顶点数据不足";
                        return load;
                    }
                    if (property.name == "x") x = value;
                    else if (property.name == "y") y = value;
                    else if (property.name == "z") z = value;
                }
                load.mesh.vertices.push_back({x, y, z});
            }
        } else if (element.name == "face") {
            std::vector<std::uint32_t> polygon;
            for (std::size_t i = 0; i < element.count; ++i) {
                polygon.clear();
                for (const Property& property : element.properties) {
                    if (property.count_type.empty()) {
                        double ignored = 0.0;
                        const bool got = format == Format::ascii
                                             ? read_scalar_ascii(property.type, ignored)
                                             : read_scalar_binary(property.type, ignored);
                        if (!got) {
                            load.error = "PLY: 面数据不足";
                            return load;
                        }
                        continue;
                    }
                    double count_value = 0.0;
                    const bool got = format == Format::ascii
                                         ? read_scalar_ascii(property.count_type, count_value)
                                         : read_scalar_binary(property.count_type, count_value);
                    if (!got) {
                        load.error = "PLY: 面列表长度缺失";
                        return load;
                    }
                    const long count = static_cast<long>(count_value);
                    if (count < 0 || count > 1000000) {
                        load.error = "PLY: 面列表长度非法";
                        return load;
                    }
                    const bool is_index_list = property.name == "vertex_indices" ||
                                               property.name == "vertex_index";
                    for (long k = 0; k < count; ++k) {
                        double value = 0.0;
                        const bool item_ok = format == Format::ascii
                                                 ? read_scalar_ascii(property.type, value)
                                                 : read_scalar_binary(property.type, value);
                        if (!item_ok) {
                            load.error = "PLY: 面索引数据不足";
                            return load;
                        }
                        if (!is_index_list) continue;
                        const long index = static_cast<long>(value);
                        if (index < 0 || static_cast<std::size_t>(index) >= load.mesh.vertices.size()) {
                            load.error = "PLY: 面索引越界";
                            return load;
                        }
                        polygon.push_back(static_cast<std::uint32_t>(index));
                    }
                }
                if (polygon.size() >= 3) detail::append_fan(load.mesh.indices, polygon);
            }
        } else {
            // 其它 element 跳过：ascii 逐行丢，binary 按属性长度推进
            for (std::size_t i = 0; i < element.count; ++i) {
                for (const Property& property : element.properties) {
                    double ignored = 0.0;
                    if (property.count_type.empty()) {
                        const bool got = format == Format::ascii
                                             ? read_scalar_ascii(property.type, ignored)
                                             : read_scalar_binary(property.type, ignored);
                        if (!got) {
                            load.error = "PLY: 未知 element 数据不足";
                            return load;
                        }
                        continue;
                    }
                    double count_value = 0.0;
                    const bool got = format == Format::ascii
                                         ? read_scalar_ascii(property.count_type, count_value)
                                         : read_scalar_binary(property.count_type, count_value);
                    if (!got) {
                        load.error = "PLY: 未知 element 列表长度缺失";
                        return load;
                    }
                    for (long k = 0; k < static_cast<long>(count_value); ++k) {
                        const bool item_ok = format == Format::ascii
                                                 ? read_scalar_ascii(property.type, ignored)
                                                 : read_scalar_binary(property.type, ignored);
                        if (!item_ok) {
                            load.error = "PLY: 未知 element 列表数据不足";
                            return load;
                        }
                    }
                }
            }
        }
    }
    return load;
}

// ---------------------------------------------------------------- STL

[[nodiscard]] inline MeshLoad load_stl(std::string_view text) {
    MeshLoad load;
    const auto* bytes = reinterpret_cast<const unsigned char*>(text.data());
    const std::size_t total = text.size();

    // 二进制判定：长度 == 84 + 50·count。只看 "solid" 前缀会误判 binary（很多导出器也这么开头）。
    if (total >= 84) {
        const std::uint32_t count = detail::read_u32_le(bytes + 80);
        if (total == 84 + static_cast<std::size_t>(count) * 50) {
            load.mesh.vertices.reserve(static_cast<std::size_t>(count) * 3);
            load.mesh.indices.reserve(static_cast<std::size_t>(count) * 3);
            for (std::size_t t = 0; t < count; ++t) {
                const unsigned char* record = bytes + 84 + t * 50;
                const unsigned char* coords = record + 12;  // 跳过法向
                for (int v = 0; v < 3; ++v) {
                    const float x = detail::read_f32_le(coords + v * 12);
                    const float y = detail::read_f32_le(coords + v * 12 + 4);
                    const float z = detail::read_f32_le(coords + v * 12 + 8);
                    load.mesh.indices.push_back(static_cast<std::uint32_t>(load.mesh.vertices.size()));
                    load.mesh.vertices.push_back({static_cast<double>(x), static_cast<double>(y),
                                                  static_cast<double>(z)});
                }
            }
            return load;
        }
    }

    detail::TokenReader reader(text);
    bool saw_solid = false;
    while (!reader.eof()) {
        const std::string_view keyword = reader.token();
        if (keyword.empty()) break;
        if (keyword == "solid") {
            saw_solid = true;
            reader.skip_line();
            continue;
        }
        if (keyword == "vertex") {
            double x = 0.0, y = 0.0, z = 0.0;
            if (!reader.read_double(x) || !reader.read_double(y) || !reader.read_double(z)) {
                load.error = "STL: vertex 行缺少坐标";
                return load;
            }
            load.mesh.indices.push_back(static_cast<std::uint32_t>(load.mesh.vertices.size()));
            load.mesh.vertices.push_back({x, y, z});
            continue;
        }
        reader.skip_line();
    }
    if (!saw_solid) load.error = "STL: 既不是二进制也不是以 solid 开头的 ASCII";
    if (load.mesh.indices.size() % 3 != 0) {
        load.mesh.indices.clear();
        load.error = "STL: 顶点数不是 3 的倍数（面不完整）";
    }
    return load;
}

}  // namespace termchart::math::mesh

#endif  // TERMCHART_MATH_MESH_MESH_IO_HPP
