# pw — Trình sinh password an toàn bằng C++17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C.svg)](https://isocpp.org/)

`pw` là công cụ dòng lệnh (CLI) nhỏ gọn, viết bằng **C++17 thuần** (không phụ thuộc thư viện ngoài), giúp tạo mật khẩu và mã PIN ngẫu nhiên an toàn trên **Linux**, **macOS** và **Windows (Vista+)**.

---

## Vì sao dùng pw?

- **An toàn mật mã (CSPRNG)**: Không dùng `std::rand()` hay PRNG thường; luôn lấy entropy trực tiếp từ nhân hệ điều hành (`/dev/urandom` trên Unix, `BCryptGenRandom` trên Windows).
- **Không thiên lệch (Unbiased)**: Áp dụng *rejection sampling* để loại bỏ hoàn toàn modulo bias và *Fisher-Yates shuffle* để xáo trộn đều với xác suất `1/n!`.
- **Không phụ thuộc thư viện ngoài**: Chỉ dùng C++17 standard library và API hệ điều hành có sẵn — biên dịch ra một file thực thi duy nhất.
- **Thân thiện với script/pipeline**: Mật khẩu ghi ra `stdout`, thông số entropy ghi ra `stderr`, hỗ trợ `-q` để dùng trong script tự động.
- **Hỗ trợ đa nền tảng**: Chạy tốt trên Linux, macOS, *BSD và Windows (hỗ trợ hiển thị UTF-8 trên Windows Console).

---

## Cài đặt

### Linux / macOS

```bash
git clone <url-repo-cua-ban> pw
cd pw
make
```

Cài đặt vào hệ thống (`/usr/local/bin/pw`, có thể cần `sudo`):

```bash
sudo make install
```

Hoặc build bằng CMake:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Windows (MinGW / MSYS2)

Mở terminal MinGW64 / MSYS2 hoặc Command Prompt có `g++` (MinGW-w64) và `make`:

```bash
make
```

Lệnh sẽ tự nhận diện `OS=Windows_NT` và tạo file `pw.exe` (tĩnh hoàn toàn với `-lbcrypt -static`, copy `pw.exe` vào thư mục nằm trong `PATH` để gọi từ bất kỳ đâu).

### Windows (MSVC / Visual Studio)

Mở **Developer Command Prompt for VS** và dùng CMake:

```bat
cmake -S . -B build
cmake --build build --config Release
```

File thực thi `pw.exe` nằm trong `build\Release\pw.exe`. Để cài vào thư mục đích:

```bat
cmake --install build --prefix C:\Tools\pw
```

---

## Sử dụng

```text
pw [options]
```

| Tùy chọn | Mô tả | Mặc định |
|---|---|---|
| `-l N` | Độ dài mật khẩu (tối đa `256`) | `16` (hoặc `6` với `--pin`) |
| `-n N` | Số lượng mật khẩu cần sinh | `1` |
| `--no-symbols` | Bỏ qua ký hiệu đặc biệt (`!@#$%^&*()-_=+[]{}?.,`) | Bật ký hiệu |
| `--no-numbers` | Bỏ qua chữ số (`0-9`) | Bật chữ số |
| `--pin` | Chế độ mã PIN (chỉ gồm số `0-9`, mặc định dài `6`) | Tắt |
| `-q`, `--quiet` | Không in dòng thống kê `entropy` ra `stderr` | In ra `stderr` |
| `-v`, `--version` | In phiên bản hiện tại (`pw 1.0.0`) và thoát | — |
| `-h`, `--help` | Hiển thị hướng dẫn sử dụng và thoát | — |

### Ví dụ

```bash
# Sinh 1 mật khẩu mặc định (16 ký tự, đủ chữ thường, chữ hoa, số, ký hiệu)
./pw

# Sinh mật khẩu dài 32 ký tự
./pw -l 32

# Sinh mật khẩu chỉ gồm chữ cái và chữ số (dễ nhập trên một số hệ thống)
./pw --no-symbols -l 20

# Sinh mã PIN 6 số mặc định hoặc 8 số
./pw --pin
./pw --pin -l 8

# Sinh 5 mật khẩu dài 24 ký tự, không in entropy (phù hợp dùng với pipe/script)
./pw -n 5 -l 24 -q
```

Đầu ra mẫu:

```text
K9#mP2@xLq7!vR4_
entropy: 102.0 bits (charset=83, len=16)
```

---

## Entropy cheat sheet

| Chế độ | Kích thước charset | Độ dài | Entropy (bits) | Mức độ bảo vệ |
|---|---|---|---|---|
| `--pin` (mặc định) | 10 | 6 | 19.9 bits | Chỉ dùng cho PIN khóa màn hình / OTP có giới hạn số lần thử |
| `--no-symbols --no-numbers -l 12` | 52 | 12 | 68.4 bits | Tạm ổn cho tài khoản ít quan trọng |
| `--no-symbols -l 16` | 62 | 16 | 95.3 bits | Tốt cho hầu hết tài khoản cá nhân |
| Mặc định (`-l 16`) | 83 | 16 | 102.0 bits | Rất mạnh cho tài khoản chính, ngân hàng, email |
| `-l 24` | 83 | 24 | 153.0 bits | Cực mạnh (khuyến nghị cho master password, API secret) |
| `-l 32` | 83 | 32 | 204.0 bits | Kháng brute-force dài hạn (> 128-bit security) |

> **Mẹo cho người mới:** Với mật khẩu thông thường, chọn từ **80 bits trở lên** (ví dụ mặc định `16` ký tự). Nếu dịch vụ không cho dùng ký hiệu đặc biệt, hãy tăng độ dài lên `20–24` với `--no-symbols`.

---

## Thuật toán

`pw` triển khai 4 thành phần cốt lõi trong [src/main.cpp](src/main.cpp):

1. **CSPRNG (`random_bytes`)**: Đọc byte ngẫu nhiên từ `/dev/urandom` (lặp chống partial read trên Linux/macOS/*BSD) hoặc gọi `BCryptGenRandom` (Windows Vista+).
2. **Rejection sampling (`random_below`)**: Loại bỏ các giá trị `r >= 2^32 - (2^32 % n)` trước khi chia lấy dư `r % n`, triệt tiêu hoàn toàn *modulo bias*.
3. **Fisher-Yates shuffle (`fisher_yates_shuffle`)**: Sau khi lấy mỗi nhóm bắt buộc 1 ký tự và điền ngẫu nhiên phần còn lại, toàn bộ chuỗi được xáo trộn tại chỗ đảm bảo mọi hoán vị có xác suất đồng nhất `1/n!`.
4. **Shannon Entropy (`compute_entropy`)**: Tính `length × log2(charset_size)` để người dùng ước lượng trực tiếp độ mạnh của cấu hình đang dùng.

---

## Test

Chạy toàn bộ 11 test cases bằng `make`:

```bash
make test
```

Hoặc chạy trực tiếp script test (sau khi đã build `pw`):

```bash
bash tests/test.sh
```

---

## Bindings cho nhiều ngôn ngữ

| Ngôn ngữ | Thư mục | Test |
|---|---|---|
| Python | `bindings/python/` | `python3 tests/test_binding.py` |
| Node.js | `bindings/node/` | `cd bindings/node && npm test` |
| Java | `bindings/java/` | `cd bindings/java && mvn compile` |
| Go | `bindings/go/` | `cd bindings/go && go test` |
| Rust | `bindings/rust/` | `cd bindings/rust && cargo test` |
| C# | `bindings/csharp/` | `cd bindings/csharp && dotnet run` |

> Chạy test Java sau khi compile: `cd bindings/java && mvn exec:java -Dexec.mainClass="com.pw.TestPw"`. Nếu chạy ở môi trường chưa cài `/usr/local/lib/libpw.so`, set `LD_LIBRARY_PATH=$(pwd)/build`.

---

## Yêu cầu

- Trình biên dịch hỗ trợ **C++17**:
  - **GCC**: `>= 7.0` (Linux, MinGW-w64)
  - **Clang**: `>= 5.0` (Linux, macOS AppleClang >= 10)
  - **MSVC**: Visual Studio `>= 2017` (19.14+)
- Công cụ build: `make` hoặc `cmake >= 3.10`
- Chạy `tests/test.sh`: cần `bash` (trên Windows dùng Git Bash / MSYS2 / WSL)

---

## License

Phát hành theo giấy phép [MIT License](LICENSE) — 2025.
