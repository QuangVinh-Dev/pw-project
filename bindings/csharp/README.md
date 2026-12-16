# pw (C# / .NET 8 Binding)

C# P/Invoke binding for `libpw` targeting `.NET 8.0`.

## Prerequisites

- .NET SDK 8.0 (`dotnet`)
- Built `libpw.so` / `libpw.dylib` / `pw.dll` (`cmake -B build && cmake --build build`)

## Build & Run Tests

```bash
cd bindings/csharp
dotnet build
LD_LIBRARY_PATH=../../build dotnet run
```

## Usage

```csharp
using Pw;

Console.WriteLine("Version: " + PwLib.Version());
Console.WriteLine("Password: " + PwLib.Generate(16));
Console.WriteLine("PIN: " + PwLib.Generate(6, PwLib.PW_FLAG_PIN));
Console.WriteLine("Entropy: " + PwLib.Entropy(16));

var gen = new PasswordGenerator(length: 32, noSymbols: true);
Console.WriteLine("OOP: " + gen.Generate());
```
