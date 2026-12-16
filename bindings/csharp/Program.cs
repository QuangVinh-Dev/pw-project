using System;
using System.Collections.Generic;
using System.Linq;
using Pw;

internal static class Program
{
    private static int _passed;
    private static int _failed;

    private static void Check(bool cond, string msg)
    {
        if (cond)
        {
            _passed++;
            Console.WriteLine($"  \u2713 {msg}");
        }
        else
        {
            _failed++;
            Console.WriteLine($"  \u2717 {msg}");
        }
    }

    private static int Main()
    {
        Console.WriteLine("Running C# binding tests...");

        // 1. Generate(16) -> string length 16
        string p16 = PwLib.Generate(16);
        Check(p16.Length == 16, "Generate(16) returns 16-char string");

        // 2. Generate(32) -> length 32
        string p32 = PwLib.Generate(32);
        Check(p32.Length == 32, "Generate(32) returns 32-char string");

        // 3. Generate(6, PW_FLAG_PIN) -> all digits
        string pin = PwLib.Generate(6, PwLib.PW_FLAG_PIN);
        Check(pin.Length == 6 && pin.All(char.IsDigit), "Generate(6, PW_FLAG_PIN) is all digits");

        // 4. Generate(20, PW_FLAG_NO_SYMBOLS) -> alphanumeric
        string noSym = PwLib.Generate(20, PwLib.PW_FLAG_NO_SYMBOLS);
        Check(noSym.Length == 20 && noSym.All(char.IsLetterOrDigit), "Generate(20, PW_FLAG_NO_SYMBOLS) is alphanumeric");

        // 5. Generate(20, PW_FLAG_NONE, 3) -> list of 3 items
        List<string> list = PwLib.Generate(20, PwLib.PW_FLAG_NONE, 3);
        Check(list.Count == 3 && list.All(s => s.Length == 20), "Generate(20, PW_FLAG_NONE, 3) returns 3 items of length 20");

        // 6. Entropy(16) -> 90 < e < 120
        double e = PwLib.Entropy(16);
        Check(e > 90.0 && e < 120.0, "Entropy(16) in range (90, 120)");

        // 7. Version() -> non-empty
        string v = PwLib.Version();
        Check(!string.IsNullOrEmpty(v), "Version() is non-empty");

        // 8. PasswordGenerator OOP works
        var gen = new PasswordGenerator(length: 32, noSymbols: true);
        string genOut = gen.Generate();
        Check(
            genOut.Length == 32 && genOut.All(char.IsLetterOrDigit) && gen.Entropy > 150.0,
            "PasswordGenerator OOP works"
        );

        // 9. Generate(0) -> throws error
        bool threwZero = false;
        try
        {
            PwLib.Generate(0);
        }
        catch (ArgumentException)
        {
            threwZero = true;
        }
        Check(threwZero, "Generate(0) throws error");

        // 10. Generate(300) -> throws error
        bool threw300 = false;
        try
        {
            PwLib.Generate(300);
        }
        catch (ArgumentException)
        {
            threw300 = true;
        }
        Check(threw300, "Generate(300) throws error");

        Console.WriteLine($"\n{_passed} passed, {_failed} failed");
        return _failed == 0 ? 0 : 1;
    }
}
