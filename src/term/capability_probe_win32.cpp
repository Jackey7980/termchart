// capability_probe_win32.cpp —— 侧探的真实 I/O（Windows 控制台）
//
// 公开头里不放 #ifdef（架构约束），平台差异全部落在本文件。
#include "termchart/term/capability_probe.hpp"

#if defined(_WIN32)
#include <windows.h>

#include <cstdio>
#include <io.h>

namespace termchart::term {
namespace {

bool is_console(DWORD std_handle) noexcept {
    const HANDLE handle = GetStdHandle(std_handle);
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD mode = 0;
    return GetConsoleMode(handle, &mode) != 0;
}

std::size_t console_write(void* /*ctx*/, const char* data, std::size_t size) {
    const HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        return 0;
    }
    // 必须开 VT 处理，否则 ESC[6n 会被当成普通字符打印出来。
    // 与 term::Terminal::enter() 的取向一致：开了不还原（终端整体都在用它）。
    DWORD mode = 0;
    if (GetConsoleMode(handle, &mode) != 0) {
        SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    DWORD written = 0;
    if (WriteConsoleA(handle, data, static_cast<DWORD>(size), &written, nullptr) == 0) {
        return 0;
    }
    return static_cast<std::size_t>(written);
}

std::size_t console_read(void* /*ctx*/, char* buffer, std::size_t capacity, int timeout_ms) {
    const HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        return 0;
    }
    // CPR 应答没有换行，行缓冲模式下永远读不到——临时切成字符模式，读完立刻还原。
    DWORD previous = 0;
    const bool mode_known = GetConsoleMode(handle, &previous) != 0;
    if (mode_known) {
        const DWORD restore_mask = static_cast<DWORD>(~(static_cast<DWORD>(ENABLE_LINE_INPUT) |
                                                      static_cast<DWORD>(ENABLE_ECHO_INPUT)));
        SetConsoleMode(handle, previous & restore_mask);
    }

    std::size_t got = 0;
    const DWORD wait = WaitForSingleObject(handle, timeout_ms > 0 ? static_cast<DWORD>(timeout_ms) : 0);
    if (wait == WAIT_OBJECT_0) {
        DWORD read = 0;
        if (ReadConsoleA(handle, buffer, static_cast<DWORD>(capacity), &read, nullptr) != 0) {
            got = static_cast<std::size_t>(read);
        }
    }

    if (mode_known) {
        SetConsoleMode(handle, previous);
    }
    return got;
}

}  // namespace

ProbeIo make_stdio_probe_io() {
    // 非交互（重定向/管道/CI）时返回无效 IO：探测在那种环境下只会拿回自己的回显。
    if (_isatty(_fileno(stdin)) == 0 || _isatty(_fileno(stdout)) == 0) {
        return ProbeIo{};
    }
    if (!is_console(STD_INPUT_HANDLE) || !is_console(STD_OUTPUT_HANDLE)) {
        return ProbeIo{};
    }
    return ProbeIo{nullptr, &console_write, &console_read};
}

}  // namespace termchart::term

#endif  // defined(_WIN32)
