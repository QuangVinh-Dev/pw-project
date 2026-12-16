
/*
 * pw - Trình sinh mật khẩu an toàn, hỗ trợ Linux, macOS, BSD và Windows.
 * Author: Quang Vinh-Dev
 * License: MIT
 */

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Chọn API sinh số ngẫu nhiên theo hệ điều hành.
#ifdef _WIN32
    #include <windows.h>
    #include <bcrypt.h>

    #ifdef _MSC_VER
        #pragma comment(lib, "bcrypt.lib")
    #endif
#else
    #include <fstream>
#endif

using namespace std;

static constexpr const char* VERSION = "1.0.0";
static constexpr int MAX_PASSWORD_LENGTH = 256;


// Đọc byte ngẫu nhiên từ nguồn của hệ điều hành.
static void random_bytes(void* buf, size_t n) {
    if (n == 0) {
        return;
    }

#ifdef _WIN32
    auto* p = static_cast<PUCHAR>(buf);
    size_t remaining = n;
    constexpr size_t MAX_CHUNK =
        static_cast<size_t>(numeric_limits<ULONG>::max());

    while (remaining > 0) {
        ULONG chunk = static_cast<ULONG>(min(remaining, MAX_CHUNK));

        NTSTATUS status = BCryptGenRandom(
            nullptr,
            p,
            chunk,
            BCRYPT_USE_SYSTEM_PREFERRED_RNG
        );

        if (status != 0) {
            throw runtime_error(
                "BCryptGenRandom thất bại (NTSTATUS=" + to_string(status) + ")"
            );
        }

        p += chunk;
        remaining -= chunk;
    }
#else
    ifstream urandom("/dev/urandom", ios::binary);

    if (!urandom) {
        throw runtime_error("Không mở được /dev/urandom");
    }

    char* p = static_cast<char*>(buf);
    size_t remaining = n;

    // Đọc tiếp nếu lần đọc trước chưa đủ số byte yêu cầu.
    while (remaining > 0) {
        urandom.read(p, static_cast<streamsize>(remaining));
        streamsize got = urandom.gcount();

        if (got <= 0) {
            throw runtime_error("Đọc dữ liệu từ /dev/urandom thất bại");
        }

        p += got;
        remaining -= static_cast<size_t>(got);
        urandom.clear();
    }
#endif
}


// Chọn số ngẫu nhiên trong khoảng [0, n - 1], tránh modulo bias.
static size_t random_below(size_t n) {
    if (n == 0) {
        throw invalid_argument("random_below(0) không hợp lệ");
    }

    if (n == 1) {
        return 0;
    }

    constexpr uint64_t RANGE =
        static_cast<uint64_t>(numeric_limits<uint32_t>::max()) + 1ULL;

    if (static_cast<uint64_t>(n) > RANGE) {
        throw invalid_argument("Giới hạn n vượt quá 2^32");
    }

    const uint64_t modulus = static_cast<uint64_t>(n);
    const uint64_t limit = RANGE - (RANGE % modulus);

    uint32_t r = 0;

    do {
        random_bytes(&r, sizeof(r));
    } while (static_cast<uint64_t>(r) >= limit);

    return static_cast<size_t>(static_cast<uint64_t>(r) % modulus);
}


// Xáo trộn chuỗi tại chỗ bằng Fisher-Yates.
static void fisher_yates_shuffle(string& s) {
    if (s.size() < 2) {
        return;
    }

    for (size_t i = s.size() - 1; i > 0; --i) {
        size_t j = random_below(i + 1);
        swap(s[i], s[j]);
    }
}


// Tính entropy lý thuyết của mật khẩu.
static double compute_entropy(size_t length, size_t charset_size) {
    return static_cast<double>(length) *
           log2(static_cast<double>(charset_size));
}


struct Options {
    int length = -1;
    int count = 1;
    bool no_symbols = false;
    bool no_numbers = false;
    bool pin_mode = false;
    bool quiet = false;
};


// In hướng dẫn sử dụng.
static void print_usage(string_view prog) {
    cerr
        << "pw " << VERSION << " — Trình sinh password an toàn\n"
        << "\n"
        << "Cách dùng: " << prog << " [options]\n"
        << "\n"
        << "Options:\n"
        << "  -l N              Độ dài (default 16, hoặc 6 cho --pin)\n"
        << "  -n N              Số password cần sinh (default 1)\n"
        << "  --no-symbols      Không dùng ký hiệu\n"
        << "  --no-numbers      Không dùng chữ số\n"
        << "  --pin             Chế độ PIN (chỉ số 0-9)\n"
        << "  -q, --quiet       Không in entropy ra stderr\n"
        << "  -v, --version     In phiên bản (pw " << VERSION << ")\n"
        << "  -h, --help        Trợ giúp\n"
        << "\n"
        << "Ví dụ:\n"
        << "  " << prog << "                  # 16 ký tự, đủ 4 loại\n"
        << "  " << prog << " -l 32            # 32 ký tự\n"
        << "  " << prog << " --no-symbols     # chỉ chữ cái + số\n"
        << "  " << prog << " --pin -l 8       # PIN 8 chữ số\n"
        << "  " << prog << " -n 5 -q          # 5 password, tắt dòng entropy\n";
}


// Chuyển tham số thành số nguyên dương và kiểm tra dữ liệu đầu vào.
static int parse_positive_int(const char* raw, string_view flag) {
    if (raw == nullptr || *raw == '\0') {
        throw invalid_argument(
            string(flag) + " cần một giá trị số nguyên dương"
        );
    }

    for (const char* p = raw; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            throw invalid_argument(
                string(flag) + " phải là số nguyên dương hợp lệ (nhận được: '" +
                raw + "')"
            );
        }
    }

    errno = 0;
    char* end = nullptr;
    long val = strtol(raw, &end, 10);

    if (errno == ERANGE || end == raw || *end != '\0' ||
        val <= 0 || val > numeric_limits<int>::max()) {
        throw invalid_argument(
            string(flag) + " phải > 0 và nằm trong phạm vi int hợp lệ"
        );
    }

    return static_cast<int>(val);
}


// Đọc và kiểm tra các tùy chọn dòng lệnh.
static Options parse_args(int argc, char** argv) {
    Options o;
    string_view prog = (argc > 0 && argv[0] != nullptr) ? argv[0] : "pw";

    for (int i = 1; i < argc; ++i) {
        string_view a = argv[i];

        if (a == "-h" || a == "--help") {
            print_usage(prog);
            exit(0);
        }
        else if (a == "-v" || a == "--version") {
            cout << "pw " << VERSION << '\n';
            exit(0);
        }
        else if (a == "-l") {
            if (i + 1 >= argc) {
                throw invalid_argument("-l thiếu giá trị độ dài");
            }

            o.length = parse_positive_int(argv[++i], "-l");
        }
        else if (a == "-n") {
            if (i + 1 >= argc) {
                throw invalid_argument("-n thiếu giá trị số lượng");
            }

            o.count = parse_positive_int(argv[++i], "-n");
        }
        else if (a == "--no-symbols") {
            o.no_symbols = true;
        }
        else if (a == "--no-numbers") {
            o.no_numbers = true;
        }
        else if (a == "--pin") {
            o.pin_mode = true;
        }
        else if (a == "-q" || a == "--quiet") {
            o.quiet = true;
        }
        else {
            throw invalid_argument(
                "Option không hợp lệ: " + string(a) +
                " (dùng -h để xem trợ giúp)"
            );
        }
    }

    return o;
}


struct Charset {
    string all;
    vector<string> required;
};


// Xây dựng tập ký tự dựa trên tùy chọn của người dùng.
static Charset build_charset(const Options& o) {
    constexpr string_view LOWER = "abcdefghijklmnopqrstuvwxyz";
    constexpr string_view UPPER = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    constexpr string_view DIGITS = "0123456789";
    constexpr string_view SYMBOLS = "!@#$%^&*()-_=+[]{}?.,";

    Charset cs;

    if (o.pin_mode) {
        if (o.no_numbers) {
            throw invalid_argument("Không thể kết hợp --pin với --no-numbers");
        }

        cs.all = string(DIGITS);
        return cs;
    }

    cs.all += LOWER;
    cs.required.emplace_back(LOWER);

    cs.all += UPPER;
    cs.required.emplace_back(UPPER);

    if (!o.no_numbers) {
        cs.all += DIGITS;
        cs.required.emplace_back(DIGITS);
    }

    if (!o.no_symbols) {
        cs.all += SYMBOLS;
        cs.required.emplace_back(SYMBOLS);
    }

    return cs;
}


// Sinh mật khẩu và bảo đảm có đủ các nhóm ký tự bắt buộc.
static string generate_password(int length, const Charset& cs) {
    if (length <= 0 || static_cast<size_t>(length) < cs.required.size()) {
        throw invalid_argument(
            "Độ dài " + to_string(length) + " quá ngắn, cần tối thiểu " +
            to_string(cs.required.size()) + " ký tự cho các nhóm bắt buộc"
        );
    }

    if (length > MAX_PASSWORD_LENGTH) {
        throw invalid_argument(
            "Độ dài quá lớn (tối đa " +
            to_string(MAX_PASSWORD_LENGTH) + ")"
        );
    }

    string pw;
    pw.reserve(static_cast<size_t>(length));

    // Lấy một ký tự ngẫu nhiên từ mỗi nhóm bắt buộc.
    for (const auto& group : cs.required) {
        pw.push_back(group[random_below(group.size())]);
    }

    // Điền các vị trí còn lại từ charset chung.
    while (static_cast<int>(pw.size()) < length) {
        pw.push_back(cs.all[random_below(cs.all.size())]);
    }

    fisher_yates_shuffle(pw);

    return pw;
}


int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    try {
        Options o = parse_args(argc, argv);

        int length = o.length;

        if (length < 0) {
            length = o.pin_mode ? 6 : 16;
        }

        Charset cs = build_charset(o);

        for (int i = 0; i < o.count; ++i) {
            cout << generate_password(length, cs) << '\n';
        }

        if (!o.quiet) {
            double bits = compute_entropy(
                static_cast<size_t>(length),
                cs.all.size()
            );

            cerr << fixed << setprecision(1)
                 << "entropy: " << bits << " bits"
                 << " (charset=" << cs.all.size()
                 << ", len=" << length << ")\n";
        }

        return 0;
    }
    catch (const exception& e) {
        cerr << "Lỗi: " << e.what() << '\n';
        return 1;
    }
}
