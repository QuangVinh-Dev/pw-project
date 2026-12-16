package pw

import (
	"testing"
	"unicode"
)

func TestGenerateBasic(t *testing.T) {
	p, err := Generate(16, FlagNone)
	if err != nil {
		t.Fatalf("Generate(16, FlagNone) failed: %v", err)
	}
	if len(p) != 16 {
		t.Fatalf("expected length 16, got %d (%q)", len(p), p)
	}
}

func TestGenerateLength(t *testing.T) {
	p, err := Generate(32, FlagNone)
	if err != nil {
		t.Fatalf("Generate(32, FlagNone) failed: %v", err)
	}
	if len(p) != 32 {
		t.Fatalf("expected length 32, got %d (%q)", len(p), p)
	}
}

func TestGeneratePin(t *testing.T) {
	pin, err := Generate(6, FlagPin)
	if err != nil {
		t.Fatalf("Generate(6, FlagPin) failed: %v", err)
	}
	if len(pin) != 6 {
		t.Fatalf("expected length 6, got %d", len(pin))
	}
	for _, r := range pin {
		if !unicode.IsDigit(r) {
			t.Fatalf("expected all digits in PIN, got %q", pin)
		}
	}
}

func TestGenerateNoSymbols(t *testing.T) {
	p, err := Generate(20, FlagNoSymbols)
	if err != nil {
		t.Fatalf("Generate(20, FlagNoSymbols) failed: %v", err)
	}
	if len(p) != 20 {
		t.Fatalf("expected length 20, got %d", len(p))
	}
	for _, r := range p {
		if !unicode.IsLetter(r) && !unicode.IsDigit(r) {
			t.Fatalf("expected alphanumeric only, got %q", p)
		}
	}
}

func TestEntropy(t *testing.T) {
	e := Entropy(16, FlagNone)
	if e <= 90.0 || e >= 120.0 {
		t.Fatalf("expected entropy in (90, 120), got %f", e)
	}
}

func TestVersion(t *testing.T) {
	v := Version()
	if v == "" {
		t.Fatal("expected non-empty version")
	}
}

func TestGeneratorOOP(t *testing.T) {
	gen := NewGenerator(32, true, false, false)
	p, err := gen.Generate()
	if err != nil {
		t.Fatalf("gen.Generate() failed: %v", err)
	}
	if len(p) != 32 {
		t.Fatalf("expected length 32, got %d", len(p))
	}
	for _, r := range p {
		if !unicode.IsLetter(r) && !unicode.IsDigit(r) {
			t.Fatalf("expected alphanumeric only, got %q", p)
		}
	}
	if gen.Entropy() <= 150.0 {
		t.Fatalf("expected entropy > 150, got %f", gen.Entropy())
	}
}

func TestInvalidLength(t *testing.T) {
	if _, err := Generate(0, FlagNone); err == nil {
		t.Fatal("expected error for length=0, got nil")
	}
	if _, err := Generate(300, FlagNone); err == nil {
		t.Fatal("expected error for length=300, got nil")
	}
}

func TestGenerateDefault(t *testing.T) {
	p, err := GenerateDefault()
	if err != nil {
		t.Fatalf("GenerateDefault() failed: %v", err)
	}
	if len(p) != 16 {
		t.Fatalf("expected length 16, got %d", len(p))
	}
}

func TestRepeatCalls(t *testing.T) {
	for i := 0; i < 100; i++ {
		p, err := Generate(16, FlagNone)
		if err != nil {
			t.Fatalf("call %d failed: %v", i, err)
		}
		if len(p) != 16 {
			t.Fatalf("call %d: expected length 16, got %d", i, len(p))
		}
	}
}
