#!/usr/bin/env python3
import sys
import os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "../bindings/python"))
import pw

def main():
    passed = failed = 0
    def check(cond, msg):
        nonlocal passed, failed
        if cond: passed += 1; print(f"  ✓ {msg}")
        else:    failed += 1; print(f"  ✗ {msg}")

    print("Running Python binding tests...")

    p = pw.generate(16)
    check(len(p) == 16, "generate 16 returns 16-char string")
    check(isinstance(p, str), "returns str")

    ps = pw.generate(20, count=3)
    check(len(ps) == 3, "count=3 returns 3 items")
    check(all(len(x) == 20 for x in ps), "all items length 20")

    pin = pw.generate(6, pw.PW_FLAG_PIN)
    check(pin.isdigit(), "PIN is all digits")

    ns = pw.generate(20, pw.PW_FLAG_NO_SYMBOLS)
    check(ns.isalnum(), "no_symbols → alphanumeric only")

    e = pw.entropy(16)
    check(90 < e < 120, "entropy in range")

    v = pw.version()
    check(len(v) > 0, "version non-empty")

    pg = pw.PasswordGenerator(length=32, no_symbols=True)
    check(len(pg.generate()) == 32, "OOP generate works")
    check(pg.entropy > 150, "OOP entropy works")

    try:
        pw.generate(0)
        check(False, "length=0 should raise")
    except ValueError:
        check(True, "length=0 raises ValueError")

    print(f"\nPython binding: {passed} passed, {failed} failed")
    return 0 if failed == 0 else 1

if __name__ == "__main__":
    sys.exit(main())