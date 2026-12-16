/* ============================================================
 * main.cpp — CLI gọi library pw_core
 * ============================================================
 * Không còn logic CSPRNG/shuffle/entropy ở đây — tất cả
 * nằm trong libpw.so. CLI chỉ parse args rồi gọi pw_generate.
 * ============================================================ */

#include "pw.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>

#ifdef _WIN32
    #include <windows.h>
#endif

static void print_usage(std::string_view prog) {
    std::cerr
        << "pw " << pw_version() << " — Trình sinh password an toàn\n"
        << "\n"
        << "Usage: " << prog << " [options]\n"
        << "\n"
        << "Options:\n"
        << "  -l N              Độ dài (default 16, hoặc 6 cho --pin)\n"
        << "  -n N              Số password cần sinh (default 1)\n"
        << "  --no-symbols      Không dùng ký hiệu\n"
        << "  --no-numbers      Không dùng chữ số\n"
        << "  --pin             Chế độ PIN (chỉ số 0-9)\n"
        << "  -q, --quiet       Không in entropy\n"
        << "  -v, --version     In phiên bản\n"
        << "  -h, --help        Trợ giúp\n";
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    int length = -1, count = 1, flags = PW_FLAG_NONE;
    bool quiet = false;

    for (int i = 1; i < argc; ++i) {
        std::string_view a = argv[i];
        if (a == "-h" || a == "--help") { print_usage(argv[0]); return 0; }
        else if (a == "-v" || a == "--version") {
            std::cout << "pw " << pw_version() << '\n';
            return 0;
        }
        else if (a == "-l" && i + 1 < argc) length = std::atoi(argv[++i]);
        else if (a == "-n" && i + 1 < argc) count  = std::atoi(argv[++i]);
        else if (a == "--no-symbols") flags |= PW_FLAG_NO_SYMBOLS;
        else if (a == "--no-numbers") flags |= PW_FLAG_NO_NUMBERS;
        else if (a == "--pin")        flags |= PW_FLAG_PIN;
        else if (a == "-q" || a == "--quiet") quiet = true;
        else {
            std::cerr << "Lỗi: option không hợp lệ: " << a << '\n';
            return 1;
        }
    }

    if (length < 0) length = (flags & PW_FLAG_PIN) ? 6 : 16;

    char buf[257];
    for (int i = 0; i < count; ++i) {
        int rc = pw_generate(buf, length, flags, sizeof(buf));
        if (rc != PW_OK) {
            std::cerr << "Lỗi: pw_generate failed (rc=" << rc << ")\n";
            return 1;
        }
        std::cout << buf << '\n';
    }

    if (!quiet) {
        double bits = pw_entropy(length, flags);
        std::cerr << std::fixed << std::setprecision(1)
                  << "entropy: " << bits << " bits\n";
    }
    return 0;
}