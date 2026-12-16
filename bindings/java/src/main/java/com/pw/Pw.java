package com.pw;

import com.sun.jna.Library;
import com.sun.jna.Native;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

public class Pw {
    public static final int PW_OK = 0;
    public static final int PW_ERR_INVALID_ARG = -1;
    public static final int PW_ERR_BUFFER_TOO_SMALL = -2;
    public static final int PW_ERR_RNG_FAILED = -3;
    public static final int PW_ERR_INTERNAL = -4;

    public static final int PW_FLAG_NONE = 0x00;
    public static final int PW_FLAG_NO_SYMBOLS = 0x01;
    public static final int PW_FLAG_NO_NUMBERS = 0x02;
    public static final int PW_FLAG_PIN = 0x04;

    static {
        String existing = System.getProperty("jna.library.path", "");
        if (existing.isEmpty()) {
            List<String> paths = new ArrayList<>();
            File localBuild = new File("../../build");
            if (localBuild.isDirectory()) {
                paths.add(localBuild.getAbsolutePath());
            }
            File usrLocalLib = new File("/usr/local/lib");
            if (usrLocalLib.isDirectory()) {
                paths.add(usrLocalLib.getAbsolutePath());
            }
            if (!paths.isEmpty()) {
                System.setProperty("jna.library.path", String.join(File.pathSeparator, paths));
            }
        }
    }

    public interface PwLib extends Library {
        PwLib INSTANCE = Native.load("pw", PwLib.class);

        int pw_generate(byte[] out, int length, int flags, int outSize);

        double pw_entropy(int length, int flags);

        String pw_version();
    }

    public static String generate() {
        return generate(16, PW_FLAG_NONE);
    }

    public static String generate(int length) {
        return generate(length, PW_FLAG_NONE);
    }

    public static String generate(int length, int flags) {
        if (length < 1 || length > 256) {
            throw new IllegalArgumentException("length must be 1-256, got " + length);
        }
        byte[] buf = new byte[length + 1];
        int rc = PwLib.INSTANCE.pw_generate(buf, length, flags, buf.length);
        if (rc == PW_ERR_INVALID_ARG) {
            throw new IllegalArgumentException("pw_generate invalid argument (code " + rc + ")");
        }
        if (rc != PW_OK) {
            throw new RuntimeException("pw_generate failed with code " + rc);
        }
        int nul = 0;
        while (nul < buf.length && buf[nul] != 0) {
            nul++;
        }
        return new String(buf, 0, nul, StandardCharsets.UTF_8);
    }

    public static List<String> generate(int length, int flags, int count) {
        if (count < 1) {
            throw new IllegalArgumentException("count must be >= 1, got " + count);
        }
        List<String> results = new ArrayList<>(count);
        for (int i = 0; i < count; i++) {
            results.add(generate(length, flags));
        }
        return results;
    }

    public static double entropy() {
        return entropy(16, PW_FLAG_NONE);
    }

    public static double entropy(int length) {
        return entropy(length, PW_FLAG_NONE);
    }

    public static double entropy(int length, int flags) {
        return PwLib.INSTANCE.pw_entropy(length, flags);
    }

    public static String version() {
        return PwLib.INSTANCE.pw_version();
    }

    public static class Generator {
        private final int length;
        private final int flags;

        public Generator() {
            this(16, false, false, false);
        }

        public Generator(int length) {
            this(length, false, false, false);
        }

        public Generator(int length, boolean noSymbols, boolean noNumbers, boolean pin) {
            this.length = length;
            int f = PW_FLAG_NONE;
            if (noSymbols) f |= PW_FLAG_NO_SYMBOLS;
            if (noNumbers) f |= PW_FLAG_NO_NUMBERS;
            if (pin) f |= PW_FLAG_PIN;
            this.flags = f;
        }

        public String generate() {
            return Pw.generate(this.length, this.flags);
        }

        public List<String> generate(int count) {
            return Pw.generate(this.length, this.flags, count);
        }

        public double entropy() {
            return Pw.entropy(this.length, this.flags);
        }
    }
}
