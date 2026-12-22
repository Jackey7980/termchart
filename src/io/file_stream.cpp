#include "termchart/io/file_stream.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string_view>
#include <utility>

#if defined(_WIN32)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <fcntl.h>
#  include <sys/mman.h>
#  include <sys/stat.h>
#  include <unistd.h>
#endif

#include "termchart/util/file.hpp"

namespace termchart::io {
namespace {

#if defined(_WIN32)
// UTF-8 路径 → UTF-16。Windows 的文件 API 只有宽字符版能正确处理中文路径。
std::wstring widen_utf8(std::string_view text) {
    if (text.empty()) return {};
    const int len = ::MultiByteToWideChar(CP_UTF8, 0, text.data(),
                                          static_cast<int>(text.size()), nullptr, 0);
    if (len <= 0) return {};
    std::wstring out(static_cast<std::size_t>(len), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), len);
    return out;
}
#endif

}  // namespace

FileStream::~FileStream() noexcept { release(); }

FileStream::FileStream(FileStream&& other) noexcept
    : map_view_(other.map_view_),
      file_handle_(other.file_handle_),
      map_handle_(other.map_handle_),
      size_(other.size_),
      pos_(other.pos_),
      buf_(std::move(other.buf_)),
      buf_len_(other.buf_len_),
      chunk_(other.chunk_),
      mapped_(other.mapped_),
      open_(other.open_) {
    // 句柄/映射所有权整体转移，源对象必须置空，否则析构会二次释放。
    other.map_view_ = nullptr;
    other.file_handle_ = nullptr;
    other.map_handle_ = nullptr;
    other.size_ = 0;
    other.pos_ = 0;
    other.buf_len_ = 0;
    other.mapped_ = false;
    other.open_ = false;
}

FileStream& FileStream::operator=(FileStream&& other) noexcept {
    if (this != &other) {
        release();
        map_view_ = other.map_view_;
        file_handle_ = other.file_handle_;
        map_handle_ = other.map_handle_;
        size_ = other.size_;
        pos_ = other.pos_;
        buf_ = std::move(other.buf_);
        buf_len_ = other.buf_len_;
        chunk_ = other.chunk_;
        mapped_ = other.mapped_;
        open_ = other.open_;
        other.map_view_ = nullptr;
        other.file_handle_ = nullptr;
        other.map_handle_ = nullptr;
        other.size_ = 0;
        other.pos_ = 0;
        other.buf_len_ = 0;
        other.mapped_ = false;
        other.open_ = false;
    }
    return *this;
}

Result<FileStream> FileStream::open(const std::string& path, std::size_t chunk,
                                    bool prefer_mmap) {
    FileStream stream;
    stream.chunk_ = chunk == 0 ? 1 : chunk;
    if (prefer_mmap && stream.map_file(path)) {
        return Result<FileStream>(std::move(stream));
    }
    if (!stream.open_buffered(path)) {
        return Unexpected<ErrorCode>(ErrorCode::IoError);
    }
    return Result<FileStream>(std::move(stream));
}

bool FileStream::map_file(const std::string& path) noexcept {
#if defined(_WIN32)
    const std::wstring wide = widen_utf8(path);
    if (wide.empty()) return false;
    HANDLE file = ::CreateFileW(wide.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if (!::GetFileSizeEx(file, &size) || size.QuadPart <= 0 ||
        static_cast<std::uint64_t>(size.QuadPart) >
            static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        // 空文件 / 32 位进程里超过 size_t 的文件：退回分块路径，绝不截断 size_。
        ::CloseHandle(file);
        return false;
    }
    HANDLE mapping = ::CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr);
    if (mapping == nullptr) {
        ::CloseHandle(file);
        return false;
    }
    void* view = ::MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
    if (view == nullptr) {
        ::CloseHandle(mapping);
        ::CloseHandle(file);
        return false;
    }
    file_handle_ = file;
    map_handle_ = mapping;
    map_view_ = view;
    size_ = static_cast<std::size_t>(size.QuadPart);
#else
    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) return false;
    struct stat info {};
    if (::fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size <= 0 ||
        static_cast<std::uintmax_t>(info.st_size) >
            static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max())) {
        ::close(fd);
        return false;
    }
    void* view = ::mmap(nullptr, static_cast<std::size_t>(info.st_size), PROT_READ, MAP_PRIVATE,
                        fd, 0);
    ::close(fd);  // 映射建立后 fd 可以立即关闭，映射区仍然有效
    if (view == MAP_FAILED) return false;
    map_view_ = view;
    size_ = static_cast<std::size_t>(info.st_size);
#endif
    mapped_ = true;
    open_ = true;
    return true;
}

bool FileStream::open_buffered(const std::string& path) noexcept {
    std::FILE* file = util::fopen_utf8(path, "rb");
    if (file == nullptr) return false;
    file_handle_ = file;
    open_ = true;
    mapped_ = false;
    // 大小只为 size()/eof() 服务（不参与读取）；取不到就记 0，不影响流式读。
    // Windows 的 long 是 32 位，>2GB 文件用 fseek/ftell 会溢出 → 必须走 64 位变体。
#if defined(_WIN32)
    if (_fseeki64(file, 0, SEEK_END) == 0) {
        const std::int64_t end = _ftelli64(file);
        if (end > 0 && static_cast<std::uint64_t>(end) <=
                           static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
            size_ = static_cast<std::size_t>(end);
        }
        _fseeki64(file, 0, SEEK_SET);
    }
#else
    if (::fseeko(file, 0, SEEK_END) == 0) {
        const off_t end = ::ftello(file);
        if (end > 0 && static_cast<std::uintmax_t>(end) <=
                           static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max())) {
            size_ = static_cast<std::size_t>(end);
        }
        ::fseeko(file, 0, SEEK_SET);
    }
#endif
    buf_.assign(chunk_, '\0');
    return true;
}

bool FileStream::read_chunk(Chunk& out) noexcept {
    if (!open_) return false;
    if (mapped_) {
        if (pos_ >= size_) return false;
        const std::size_t n = std::min(chunk_, size_ - pos_);
        out = Chunk(static_cast<const char*>(map_view_) + pos_, n);
        pos_ += n;
        return true;
    }
    auto* file = static_cast<std::FILE*>(file_handle_);
    if (file == nullptr) return false;
    if (buf_.size() != chunk_) buf_.assign(chunk_, '\0');
    const std::size_t got = std::fread(buf_.data(), 1, buf_.size(), file);
    if (got == 0) return false;
    buf_len_ = got;
    out = Chunk(buf_.data(), got);
    pos_ += got;
    return true;
}

bool FileStream::eof() const noexcept {
    if (!open_) return true;
    if (mapped_) return pos_ >= size_;
    std::FILE* file = static_cast<std::FILE*>(file_handle_);
    if (file == nullptr) return true;
    // feof() 只有在 fread 尝试越过末尾之后才置位：刚读完最后一块时它还是 false，
    // 会让 eof() 与 read_chunk() 自相矛盾。已知文件大小时按游标精确判定。
    if (size_ > 0 && pos_ >= size_) return true;
    return std::feof(file) != 0;  // 未知大小（管道等）：只能靠 feof
}

std::span<const char> FileStream::whole() const noexcept {
    if (!mapped_ || map_view_ == nullptr) return {};
    return std::span<const char>(static_cast<const char*>(map_view_), size_);
}

void FileStream::close() noexcept { release(); }

void FileStream::release() noexcept {
#if defined(_WIN32)
    if (mapped_) {
        if (map_view_ != nullptr) ::UnmapViewOfFile(map_view_);
        if (map_handle_ != nullptr) ::CloseHandle(static_cast<HANDLE>(map_handle_));
        if (file_handle_ != nullptr) ::CloseHandle(static_cast<HANDLE>(file_handle_));
    } else if (file_handle_ != nullptr) {
        std::fclose(static_cast<std::FILE*>(file_handle_));
    }
#else
    if (mapped_) {
        if (map_view_ != nullptr) ::munmap(map_view_, size_);
    } else if (file_handle_ != nullptr) {
        std::fclose(static_cast<std::FILE*>(file_handle_));
    }
#endif
    map_view_ = nullptr;
    map_handle_ = nullptr;
    file_handle_ = nullptr;
    size_ = 0;
    pos_ = 0;
    buf_len_ = 0;
    buf_.clear();
    mapped_ = false;
    open_ = false;
}

}  // namespace termchart::io
