// The log keeps every line, whoever writes it (src/platform/log_streams.cpp): this program's stdout and stderr, and
// writes straight to the standard handles and to stderr's own handle, as a library with its own way of writing does.
// On Windows those raw writes wrote over the stdout lines before them while the streams were only freopened.
#include "platform/log_streams.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
static void raw(void* handle, const char* text) {
    DWORD n = 0;
    WriteFile(static_cast<HANDLE>(handle), text, static_cast<DWORD>(std::strlen(text)), &n, nullptr);
}
static void* raw_stderr() { return GetStdHandle(STD_ERROR_HANDLE); }
static void* raw_stdout() { return GetStdHandle(STD_OUTPUT_HANDLE); }
static void* raw_fd2() { return reinterpret_cast<void*>(_get_osfhandle(2)); }
#define NL "\r\n"
#else
#include <unistd.h>
static void raw(void* fd, const char* text) {
    if (write(static_cast<int>(reinterpret_cast<intptr_t>(fd)), text, std::strlen(text)) < 0) {
    }
}
static void* raw_stderr() { return reinterpret_cast<void*>(intptr_t{2}); }
static void* raw_stdout() { return reinterpret_cast<void*>(intptr_t{1}); }
static void* raw_fd2() { return reinterpret_cast<void*>(intptr_t{2}); }
#define NL "\n"
#endif

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "log_streams_test.log";
    if (!chr::platform::log_streams_to(path)) {
        std::fprintf(stderr, "log_streams_test: %s could not be made\n", path.c_str());
        return 1;
    }
    std::printf("1 stdout\n");
    std::fflush(stdout);
    std::fprintf(stderr, "2 stderr\n");
    std::printf("3 stdout\n");
    std::fflush(stdout);
    raw(raw_stderr(), "4 the standard error handle" NL);
    std::printf("5 stdout\n");
    std::fflush(stdout);
    raw(raw_fd2(), "6 stderr's own handle" NL);
    std::printf("7 stdout\n");
    std::fflush(stdout);
    raw(raw_stdout(), "8 the standard output handle" NL);
    std::printf("9 stdout\n");
    std::fflush(stdout);
    std::ifstream in(path, std::ios::binary);
    std::stringstream all;
    all << in.rdbuf();
    std::string text = all.str(), want;
    for (const char* line : {"1 stdout", "2 stderr", "3 stdout", "4 the standard error handle", "5 stdout",
                             "6 stderr's own handle", "7 stdout", "8 the standard output handle", "9 stdout"})
        want += std::string(line) + NL;
    if (text != want) {
        std::fprintf(stderr, "log_streams_test: FAIL, the log holds:\n%s", text.c_str());
        return 1;
    }
    std::fprintf(stderr, "log_streams_test: all 9 lines kept, in order\n");
    return 0;
}
