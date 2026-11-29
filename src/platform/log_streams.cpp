#include "platform/log_streams.h"

#include <cstdio>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#endif

namespace chr::platform {

bool log_streams_to(const std::string& path) {
    // freopen closes a stream it can't open: see first that it can. This empties the log too.
    std::FILE* log = std::fopen(path.c_str(), "w");
    if (!log) return false;
    std::fclose(log);
    // Both append: each has its own place in the file, and one that only writes would write over the other's lines.
    if (!std::freopen(path.c_str(), "a", stdout) || !std::freopen(path.c_str(), "a", stderr)) return false;
    std::setvbuf(stderr, nullptr, _IONBF, 0);
#if defined(_WIN32)
    // Windows' C library appends by moving to the end before each of its own writes, on each stream's handle apart.
    // A write straight to stderr's handle (WriteFile, as the Vulkan loader does) lands where that handle last was and
    // writes over the lines stdout wrote since. One handle opened for appending only, under both streams and as both
    // standard handles: Windows itself puts every write at the end. Left as freopen made them if it can't be opened.
    const HANDLE h = CreateFileA(path.c_str(), FILE_APPEND_DATA | SYNCHRONIZE,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return true;
    const int fd = _open_osfhandle(reinterpret_cast<intptr_t>(h), _O_WRONLY | _O_APPEND | _O_TEXT);
    if (fd < 0) {
        CloseHandle(h);
        return true;
    }
    std::fflush(stdout);
    std::fflush(stderr);
    if (_dup2(fd, _fileno(stdout)) == 0 && _dup2(fd, _fileno(stderr)) == 0) {
        SetStdHandle(STD_OUTPUT_HANDLE, reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(stdout))));
        SetStdHandle(STD_ERROR_HANDLE, reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(stderr))));
    }
    _close(fd);
#endif
    return true;
}

}  // namespace chr::platform
