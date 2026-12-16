# pw-native (Node.js Binding)

Native Node.js FFI binding for `libpw` using `ffi-napi` and `ref-napi`.

## Installation

Make sure `libpw.so` (Linux), `libpw.dylib` (macOS), or `pw.dll` (Windows) is built (`cmake -B build && cmake --build build`) or installed in `/usr/local/lib`.

```bash
cd bindings/node
npm install
```

On Node.js 20+ / 26+, if `ffi-napi` fails to build under C++20 strict checks, install with:

```bash
CXXFLAGS="-std=gnu++17 -fpermissive" npm install
```

## Usage

```js
const pw = require('./pw');

console.log('Version:', pw.version());
console.log('Password:', pw.generate(16));
console.log('PIN:', pw.generate(6, pw.PW_FLAG_PIN));
console.log('Batch:', pw.generate(20, pw.PW_FLAG_NO_SYMBOLS, 3));
console.log('Entropy:', pw.entropy(16, pw.PW_FLAG_NONE));

const gen = new pw.PasswordGenerator({ length: 32, noSymbols: true });
console.log('OOP:', gen.generate(), 'entropy:', gen.entropy);
```

## Testing

```bash
npm test
```
