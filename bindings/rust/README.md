# pw-native (Rust Binding)

Rust FFI binding for `libpw` generated with `bindgen`.

## Prerequisites

- Rust toolchain (`rustc`, `cargo`)
- `libclang-dev` (required by `bindgen`)
- Built `libpw.so` / `libpw.dylib` / `pw.dll` (`cmake -B build && cmake --build build`)

## Build & Test

```bash
cd bindings/rust
cargo build
cargo test
cargo run --example basic
```

## Usage

```rust
use pw_native::{entropy, generate, version, Generator, PW_FLAG_NONE, PW_FLAG_PIN};

let ver = version();
let pw = generate(16, PW_FLAG_NONE).unwrap();
let pin = generate(6, PW_FLAG_PIN).unwrap();
let bits = entropy(16, PW_FLAG_NONE);

let gen = Generator::new(32, true, false, false);
let custom = gen.generate().unwrap();
```
