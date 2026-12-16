#include <pw.h>
#include <cstdio>
#include <cstring>

static int passed = 0, failed = 0;

#define CHECK(cond, msg) do { \
    if (cond) { passed++; std::printf("  ✓ %s\n", msg); } \
    else      { failed++; std::printf("  ✗ %s\n", msg); } \
} while(0)

int main() {
    std::printf("Running C ABI tests...\n");

    char buf[257];

    CHECK(pw_generate(buf, 16, PW_FLAG_NONE, sizeof(buf)) == PW_OK,
          "generate 16 returns OK");
    CHECK(std::strlen(buf) == 16, "output length is 16");

    CHECK(pw_generate(buf, 6, PW_FLAG_PIN, sizeof(buf)) == PW_OK,
          "PIN generate OK");
    bool all_digits = true;
    for (int i = 0; i < 6; i++)
        if (buf[i] < '0' || buf[i] > '9') all_digits = false;
    CHECK(all_digits, "PIN is all digits");

    CHECK(pw_generate(buf, 32, PW_FLAG_NONE, 10) == PW_ERR_BUFFER_TOO_SMALL,
          "small buffer returns error");
    CHECK(pw_generate(nullptr, 16, PW_FLAG_NONE, sizeof(buf)) == PW_ERR_INVALID_ARG,
          "null buffer returns error");
    CHECK(pw_generate(buf, 0, PW_FLAG_NONE, sizeof(buf)) == PW_ERR_INVALID_ARG,
          "zero length returns error");
    CHECK(pw_generate(buf, 300, PW_FLAG_NONE, sizeof(buf)) == PW_ERR_INVALID_ARG,
          "length > 256 returns error");

    double e = pw_entropy(16, PW_FLAG_NONE);
    CHECK(e > 90.0 && e < 120.0, "entropy in reasonable range");

    CHECK(pw_version() != nullptr, "version not null");
    CHECK(std::strlen(pw_version()) > 0, "version not empty");

    for (int i = 0; i < 100; i++)
        CHECK(pw_generate(buf, 16, PW_FLAG_NONE, sizeof(buf)) == PW_OK,
              "repeat call OK");

    std::printf("\nC ABI: %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}