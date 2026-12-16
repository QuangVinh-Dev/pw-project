using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

namespace Pw
{
    public static class PwLib
    {
#if WINDOWS
        private const string LIB = "pw";
#elif MACOS
        private const string LIB = "libpw.dylib";
#else
        private const string LIB = "libpw.so";
#endif

        public const int PW_OK = 0;
        public const int PW_ERR_INVALID_ARG = -1;
        public const int PW_ERR_BUFFER_TOO_SMALL = -2;
        public const int PW_ERR_RNG_FAILED = -3;
        public const int PW_ERR_INTERNAL = -4;

        public const int PW_FLAG_NONE = 0x00;
        public const int PW_FLAG_NO_SYMBOLS = 0x01;
        public const int PW_FLAG_NO_NUMBERS = 0x02;
        public const int PW_FLAG_PIN = 0x04;

        static PwLib()
        {
            NativeLibrary.SetDllImportResolver(typeof(PwLib).Assembly, ResolveNativeLibrary);
        }

        private static IntPtr ResolveNativeLibrary(string libraryName, Assembly assembly, DllImportSearchPath? searchPath)
        {
            if (libraryName != LIB)
            {
                return IntPtr.Zero;
            }

            if (NativeLibrary.TryLoad(libraryName, assembly, searchPath, out IntPtr defaultHandle))
            {
                return defaultHandle;
            }

            string[] names;
            if (RuntimeInformation.IsOSPlatform(OSPlatform.Windows))
            {
                names = new[] { "pw.dll", "libpw.dll" };
            }
            else if (RuntimeInformation.IsOSPlatform(OSPlatform.OSX))
            {
                names = new[] { "libpw.dylib" };
            }
            else
            {
                names = new[] { "libpw.so", "libpw.so.1", "libpw.so.1.0.0" };
            }

            string[] searchDirs =
            {
                Directory.GetCurrentDirectory(),
                Path.GetFullPath(Path.Combine(Directory.GetCurrentDirectory(), "../../build")),
                Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "../../../../../build")),
                "/usr/local/lib"
            };

            foreach (string dir in searchDirs)
            {
                foreach (string name in names)
                {
                    string candidate = Path.Combine(dir, name);
                    if (File.Exists(candidate) && NativeLibrary.TryLoad(candidate, out IntPtr handle))
                    {
                        return handle;
                    }
                }
            }

            foreach (string name in names)
            {
                if (NativeLibrary.TryLoad(name, assembly, searchPath, out IntPtr handle))
                {
                    return handle;
                }
            }

            return IntPtr.Zero;
        }

        [DllImport(LIB, CallingConvention = CallingConvention.Cdecl, EntryPoint = "pw_generate")]
        private static extern int pw_generate([Out] byte[] outBuf, int length, int flags, int outSize);

        [DllImport(LIB, CallingConvention = CallingConvention.Cdecl, EntryPoint = "pw_entropy")]
        private static extern double pw_entropy(int length, int flags);

        [DllImport(LIB, CallingConvention = CallingConvention.Cdecl, EntryPoint = "pw_version")]
        private static extern IntPtr pw_version();

        public static string Generate(int length = 16, int flags = PW_FLAG_NONE)
        {
            if (length < 1 || length > 256)
            {
                throw new ArgumentOutOfRangeException(nameof(length), $"length must be 1-256, got {length}");
            }

            byte[] buf = new byte[length + 1];
            int rc = pw_generate(buf, length, flags, buf.Length);
            if (rc == PW_ERR_INVALID_ARG)
            {
                throw new ArgumentException($"pw_generate invalid argument (code {rc})");
            }
            if (rc != PW_OK)
            {
                throw new InvalidOperationException($"pw_generate failed with code {rc}");
            }

            int nul = Array.IndexOf(buf, (byte)0);
            int actualLen = nul >= 0 ? nul : buf.Length;
            return Encoding.UTF8.GetString(buf, 0, actualLen);
        }

        public static List<string> Generate(int length, int flags, int count)
        {
            if (count < 1)
            {
                throw new ArgumentOutOfRangeException(nameof(count), $"count must be >= 1, got {count}");
            }

            var results = new List<string>(count);
            for (int i = 0; i < count; i++)
            {
                results.Add(Generate(length, flags));
            }
            return results;
        }

        public static double Entropy(int length = 16, int flags = PW_FLAG_NONE)
        {
            return pw_entropy(length, flags);
        }

        public static string Version()
        {
            IntPtr ptr = pw_version();
            return ptr == IntPtr.Zero ? string.Empty : (Marshal.PtrToStringUTF8(ptr) ?? string.Empty);
        }
    }

    public class PasswordGenerator
    {
        public int Length { get; }
        public int Flags { get; }

        public PasswordGenerator(int length = 16, bool noSymbols = false, bool noNumbers = false, bool pin = false)
        {
            Length = length;
            int flags = PwLib.PW_FLAG_NONE;
            if (noSymbols) flags |= PwLib.PW_FLAG_NO_SYMBOLS;
            if (noNumbers) flags |= PwLib.PW_FLAG_NO_NUMBERS;
            if (pin) flags |= PwLib.PW_FLAG_PIN;
            Flags = flags;
        }

        public string Generate() => PwLib.Generate(Length, Flags);

        public List<string> Generate(int count) => PwLib.Generate(Length, Flags, count);

        public double Entropy => PwLib.Entropy(Length, Flags);
    }
}
