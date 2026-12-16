package com.pw;

import java.util.List;

public class TestPw {
    private static int passed = 0;
    private static int failed = 0;

    private static void check(boolean cond, String msg) {
        if (cond) {
            passed++;
            System.out.println("  \u2713 " + msg);
        } else {
            failed++;
            System.out.println("  \u2717 " + msg);
        }
    }

    public static void main(String[] args) {
        System.out.println("Running Java binding tests...");

        // 1. generate(16) -> string length 16
        String p16 = Pw.generate(16);
        check(p16 != null && p16.length() == 16, "generate(16) returns 16-char string");

        // 2. generate(32) -> length 32
        String p32 = Pw.generate(32);
        check(p32 != null && p32.length() == 32, "generate(32) returns 32-char string");

        // 3. generate(6, PIN) -> all digits
        String pin = Pw.generate(6, Pw.PW_FLAG_PIN);
        check(pin != null && pin.matches("\\d{6}"), "generate(6, PW_FLAG_PIN) is all digits");

        // 4. generate(20, NO_SYMBOLS) -> alphanumeric
        String noSym = Pw.generate(20, Pw.PW_FLAG_NO_SYMBOLS);
        check(noSym != null && noSym.matches("[A-Za-z0-9]{20}"), "generate(20, PW_FLAG_NO_SYMBOLS) is alphanumeric");

        // 5. generate(20, NONE, 3) -> list of 3 items
        List<String> list = Pw.generate(20, Pw.PW_FLAG_NONE, 3);
        boolean listOk = list != null && list.size() == 3 && list.stream().allMatch(s -> s.length() == 20);
        check(listOk, "generate(20, PW_FLAG_NONE, 3) returns 3 items of length 20");

        // 6. entropy(16) -> 90 < e < 120
        double e = Pw.entropy(16);
        check(e > 90.0 && e < 120.0, "entropy(16) in range (90, 120)");

        // 7. version() -> non-empty
        String v = Pw.version();
        check(v != null && !v.isEmpty(), "version() is non-empty");

        // 8. Generator OOP works
        Pw.Generator gen = new Pw.Generator(32, true, false, false);
        String genOut = gen.generate();
        check(
            genOut != null && genOut.length() == 32 && genOut.matches("[A-Za-z0-9]{32}") && gen.entropy() > 150.0,
            "Pw.Generator OOP works"
        );

        // 9. generate(0) -> throws error
        boolean threwZero = false;
        try {
            Pw.generate(0);
        } catch (IllegalArgumentException ex) {
            threwZero = true;
        }
        check(threwZero, "generate(0) throws error");

        // 10. generate(300) -> throws error
        boolean threw300 = false;
        try {
            Pw.generate(300);
        } catch (IllegalArgumentException ex) {
            threw300 = true;
        }
        check(threw300, "generate(300) throws error");

        System.out.println("\n" + passed + " passed, " + failed + " failed");
        if (failed > 0) {
            System.exit(1);
        }
    }
}
