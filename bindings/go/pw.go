package pw

/*
#cgo CFLAGS: -I${SRCDIR}/../../include -I/usr/local/include
#cgo LDFLAGS: -L${SRCDIR}/../../build -L/usr/local/lib -lpw
#cgo linux LDFLAGS: -Wl,-rpath,${SRCDIR}/../../build
#cgo darwin LDFLAGS: -Wl,-rpath,${SRCDIR}/../../build
#include <pw.h>
*/
import "C"
import (
	"bytes"
	"fmt"
	"unsafe"
)

const (
	OK                = int(C.PW_OK)
	ErrInvalidArg     = int(C.PW_ERR_INVALID_ARG)
	ErrBufferTooSmall = int(C.PW_ERR_BUFFER_TOO_SMALL)
	ErrRNGFailed      = int(C.PW_ERR_RNG_FAILED)
	ErrInternal       = int(C.PW_ERR_INTERNAL)
)

const (
	FlagNone      = int(C.PW_FLAG_NONE)
	FlagNoSymbols = int(C.PW_FLAG_NO_SYMBOLS)
	FlagNoNumbers = int(C.PW_FLAG_NO_NUMBERS)
	FlagPin       = int(C.PW_FLAG_PIN)
)

// Generate creates a password of the specified length (1..256) and flags.
func Generate(length int, flags int) (string, error) {
	if length < 1 || length > 256 {
		return "", fmt.Errorf("length must be 1-256, got %d", length)
	}

	buf := make([]byte, length+1)
	rc := int(C.pw_generate(
		(*C.char)(unsafe.Pointer(&buf[0])),
		C.int(length),
		C.int(flags),
		C.int(len(buf)),
	))
	if rc != OK {
		return "", fmt.Errorf("pw_generate failed with code %d", rc)
	}

	if idx := bytes.IndexByte(buf, 0); idx >= 0 {
		return string(buf[:idx]), nil
	}
	return string(buf), nil
}

// GenerateDefault creates a 16-character password with default flags.
func GenerateDefault() (string, error) {
	return Generate(16, FlagNone)
}

// GenerateBatch creates count passwords with the given length and flags.
func GenerateBatch(length int, flags int, count int) ([]string, error) {
	if count < 1 {
		return nil, fmt.Errorf("count must be >= 1, got %d", count)
	}
	results := make([]string, 0, count)
	for i := 0; i < count; i++ {
		pw, err := Generate(length, flags)
		if err != nil {
			return nil, err
		}
		results = append(results, pw)
	}
	return results, nil
}

// Entropy returns the password entropy in bits for the given length and flags.
func Entropy(length int, flags int) float64 {
	return float64(C.pw_entropy(C.int(length), C.int(flags)))
}

// Version returns the libpw version string.
func Version() string {
	return C.GoString(C.pw_version())
}

// Generator wraps password configuration for repeated generation.
type Generator struct {
	Length int
	Flags  int
}

// NewGenerator creates a configured Generator instance.
func NewGenerator(length int, noSymbols bool, noNumbers bool, pin bool) *Generator {
	flags := FlagNone
	if noSymbols {
		flags |= FlagNoSymbols
	}
	if noNumbers {
		flags |= FlagNoNumbers
	}
	if pin {
		flags |= FlagPin
	}
	return &Generator{
		Length: length,
		Flags:  flags,
	}
}

// Generate creates a password using the generator's configuration.
func (g *Generator) Generate() (string, error) {
	return Generate(g.Length, g.Flags)
}

// Entropy returns the entropy in bits for the generator's configuration.
func (g *Generator) Entropy() float64 {
	return Entropy(g.Length, g.Flags)
}
