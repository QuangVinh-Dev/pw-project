#!/usr/bin/env bash
# Bộ test cho pw (11 test cases). Chạy: make test
set -u

PW=./pw
PASS=0
FAIL=0

ok()   { PASS=$((PASS + 1)); echo "  ✓ $1"; }
fail() { FAIL=$((FAIL + 1)); echo "  ✗ $1"; }

expect_len() {
    local desc="$1" len="$2"; shift 2
    local out
    out=$("$PW" -q "$@" 2>/dev/null)
    if [ "${#out}" -eq "$len" ]; then
        ok "$desc"
    else
        fail "$desc (got ${#out})"
    fi
}

echo "Running pw tests..."

# Test 1: độ dài mặc định = 16
expect_len "default length is 16" 16

# Test 2: -l 32
expect_len "-l 32" 32 -l 32

# Test 3: --pin mặc định = 6 số
expect_len "--pin default = 6" 6 --pin

# Test 4: --pin -l 8
expect_len "--pin -l 8" 8 --pin -l 8

# Test 5: --pin chỉ có số
out=$("$PW" -q --pin 2>/dev/null)
if [[ "$out" =~ ^[0-9]+$ ]]; then
    ok "--pin only digits"
else
    fail "--pin only digits (got '$out')"
fi

# Test 6: --no-symbols -l 32 chỉ có [A-Za-z0-9]
out=$("$PW" -q --no-symbols -l 32 2>/dev/null)
if LC_ALL=C grep -Eq '^[A-Za-z0-9]+$' <<< "$out"; then
    ok "--no-symbols excludes symbols"
else
    fail "--no-symbols (got '$out')"
fi

# Test 7: -l 16 mặc định có đủ 4 loại ký tự (lower, upper, digit, symbol)
out=$("$PW" -q -l 16 2>/dev/null)
has_lower=$(printf '%s\n' "$out" | LC_ALL=C grep -c '[a-z]' || true)
has_upper=$(printf '%s\n' "$out" | LC_ALL=C grep -c '[A-Z]' || true)
has_digit=$(printf '%s\n' "$out" | LC_ALL=C grep -c '[0-9]' || true)
has_sym=$(printf '%s\n' "$out"   | LC_ALL=C grep -c '[^A-Za-z0-9]' || true)
if [ "$has_lower" -gt 0 ] && [ "$has_upper" -gt 0 ] && \
   [ "$has_digit" -gt 0 ] && [ "$has_sym" -gt 0 ]; then
    ok "default has all 4 char types"
else
    fail "default missing a char type (got '$out')"
fi

# Test 8: -n 5 in đúng 5 dòng
lines=$("$PW" -q -n 5 2>/dev/null | wc -l)
if [ "$lines" -eq 5 ]; then
    ok "-n 5 produces 5 lines"
else
    fail "-n 5 (got $lines)"
fi

# Test 9: -l 3 fail (exit code != 0)
if ! "$PW" -q -l 3 >/dev/null 2>&1; then
    ok "-l 3 rejected"
else
    fail "-l 3 should fail"
fi

# Test 10: -q không in gì ra stderr
err=$("$PW" -q 2>&1 >/dev/null)
if [ -z "$err" ]; then
    ok "-q suppresses stderr"
else
    fail "-q still prints stderr ('$err')"
fi

# Test 11: không -q thì stderr chứa "entropy"
err=$("$PW" 2>&1 >/dev/null)
if printf '%s\n' "$err" | grep -q "entropy"; then
    ok "entropy shown by default"
else
    fail "entropy missing ('$err')"
fi

echo ""
echo "Kết quả: $PASS passed, $FAIL failed"
[ "$FAIL" -eq 0 ]
