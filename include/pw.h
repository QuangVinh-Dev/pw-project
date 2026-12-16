/* ============================================================
 * pw.h — C API cho thư viện pw
 * ============================================================
 *
 * Đây là header public. Mọi ngôn ngữ có FFI đều dùng header này
 * để gọi library pw.
 *
 * Quy ước ABI:
 *   - Return int: 0 = OK, khác 0 = mã lỗi
 *   - Buffer do CALLER cấp phát (library không malloc)
 *   - String là UTF-8, null-terminated
 *   - Thread-safe (không có global state)
 *   - KHÔNG throw C++ exception ra ngoài
 * ============================================================ */

#ifndef PW_H
#define PW_H

#ifdef __cplusplus
extern "C" {
#endif

/* ── Error codes ─────────────────────────────────────── */
#define PW_OK                     0
#define PW_ERR_INVALID_ARG       -1
#define PW_ERR_BUFFER_TOO_SMALL  -2
#define PW_ERR_RNG_FAILED        -3
#define PW_ERR_INTERNAL          -4

/* ── Flags (bitmask, có thể OR) ──────────────────────── */
#define PW_FLAG_NONE        0x00   /* Mặc định: đủ 4 loại ký tự */
#define PW_FLAG_NO_SYMBOLS  0x01   /* Không dùng ký hiệu */
#define PW_FLAG_NO_NUMBERS  0x02   /* Không dùng chữ số */
#define PW_FLAG_PIN         0x04   /* Chỉ số 0-9 */

/*
 * Sinh password vào buffer `out`.
 *
 * Tham số:
 *   out       : buffer caller cấp, phải >= length + 1 byte
 *   length    : độ dài password (không tính '\0'), 1..256
 *   flags     : tổ hợp PW_FLAG_*
 *   out_size  : kích thước thực của `out` (tính cả '\0')
 *
 * Trả về:
 *   PW_OK                  : thành công
 *   PW_ERR_INVALID_ARG     : out=NULL, length < 1 hoặc > 256
 *   PW_ERR_BUFFER_TOO_SMALL: out_size < length + 1
 *   PW_ERR_RNG_FAILED      : không đọc được /dev/urandom
 *
 * Ví dụ:
 *   char buf[33];
 *   int rc = pw_generate(buf, 32, PW_FLAG_NONE, sizeof(buf));
 *   if (rc == PW_OK) printf("%s\n", buf);
 */
int pw_generate(char* out, int length, int flags, int out_size);

/*
 * Tính entropy (bits) của password.
 * Return: entropy, hoặc -1.0 nếu length <= 0.
 */
double pw_entropy(int length, int flags);

/*
 * Version string. Static — KHÔNG free.
 */
const char* pw_version(void);

#ifdef __cplusplus
}
#endif
#endif /* PW_H */