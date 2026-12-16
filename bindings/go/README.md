# pw (Go Binding)

Go cgo binding for `libpw`.

## Prerequisites

- Go 1.21+
- GCC/Clang (cgo enabled)
- Built `libpw.so` / `libpw.dylib` / `pw.dll` (`cmake -B build && cmake --build build`)

## Testing

```bash
cd bindings/go
CGO_LDFLAGS="-L$(pwd)/../../build -lpw" \
CGO_CFLAGS="-I$(pwd)/../../include" \
LD_LIBRARY_PATH="$(pwd)/../../build" \
go test -v
```

## Usage

```go
package main

import (
    "fmt"
    pw "github.com/yourusername/pw/bindings/go"
)

func main() {
    fmt.Println("Version:", pw.Version())
    p, _ := pw.Generate(16, pw.FlagNone)
    fmt.Println("Password:", p)
    fmt.Println("Entropy:", pw.Entropy(16, pw.FlagNone))

    gen := pw.NewGenerator(32, true, false, false)
    custom, _ := gen.Generate()
    fmt.Println("OOP:", custom)
}
```
