"""pw — Python binding cho libpw.so (ctypes)."""
import ctypes
import os
import sys

def _load_lib():
    if sys.platform == "win32":
        names = ["pw.dll", "libpw.dll"]
    elif sys.platform == "darwin":
        names = ["libpw.dylib"]
    else:
        names = ["libpw.so", "libpw.so.1", "libpw.so.1.0.0"]

    search_dirs = [
        os.path.dirname(__file__),
        "/usr/local/lib",
        os.path.join(os.path.dirname(__file__), "../../build"),
    ]

    for d in search_dirs:
        for name in names:
            p = os.path.join(d, name)
            if os.path.exists(p):
                return ctypes.CDLL(p)

    for name in names:
        try:
            return ctypes.CDLL(name)
        except OSError:
            continue
    raise OSError("Không tìm thấy libpw. Đã build chưa?")

_lib = _load_lib()

_lib.pw_generate.argtypes = [ctypes.c_char_p, ctypes.c_int,
                              ctypes.c_int, ctypes.c_int]
_lib.pw_generate.restype = ctypes.c_int
_lib.pw_entropy.argtypes = [ctypes.c_int, ctypes.c_int]
_lib.pw_entropy.restype = ctypes.c_double
_lib.pw_version.restype = ctypes.c_char_p

PW_FLAG_NONE        = 0x00
PW_FLAG_NO_SYMBOLS  = 0x01
PW_FLAG_NO_NUMBERS  = 0x02
PW_FLAG_PIN         = 0x04

def generate(length=16, flags=PW_FLAG_NONE, count=1):
    if length < 1 or length > 256:
        raise ValueError(f"length must be 1-256, got {length}")
    buf = ctypes.create_string_buffer(length + 1)
    results = []
    for _ in range(count):
        rc = _lib.pw_generate(buf, length, flags, len(buf))
        if rc != 0:
            raise RuntimeError(f"pw_generate failed: {rc}")
        results.append(buf.value.decode("utf-8"))
    return results[0] if count == 1 else results

def entropy(length=16, flags=PW_FLAG_NONE):
    return _lib.pw_entropy(length, flags)

def version():
    return _lib.pw_version().decode("utf-8")

class PasswordGenerator:
    def __init__(self, length=16, no_symbols=False, no_numbers=False, pin=False):
        self.length = length
        self.flags = PW_FLAG_NONE
        if no_symbols: self.flags |= PW_FLAG_NO_SYMBOLS
        if no_numbers: self.flags |= PW_FLAG_NO_NUMBERS
        if pin:        self.flags |= PW_FLAG_PIN

    def generate(self, count=1):
        return generate(self.length, self.flags, count)

    @property
    def entropy(self):
        return entropy(self.length, self.flags)