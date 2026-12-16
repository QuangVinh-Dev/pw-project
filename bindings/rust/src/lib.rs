#[allow(non_upper_case_globals, non_camel_case_types, non_snake_case, dead_code)]
mod bindings;

use std::ffi::CStr;
use std::os::raw::{c_char, c_int};

pub const PW_OK: i32 = bindings::PW_OK as i32;
pub const PW_ERR_INVALID_ARG: i32 = bindings::PW_ERR_INVALID_ARG as i32;
pub const PW_ERR_BUFFER_TOO_SMALL: i32 = bindings::PW_ERR_BUFFER_TOO_SMALL as i32;
pub const PW_ERR_RNG_FAILED: i32 = bindings::PW_ERR_RNG_FAILED as i32;
pub const PW_ERR_INTERNAL: i32 = bindings::PW_ERR_INTERNAL as i32;

pub const PW_FLAG_NONE: i32 = bindings::PW_FLAG_NONE as i32;
pub const PW_FLAG_NO_SYMBOLS: i32 = bindings::PW_FLAG_NO_SYMBOLS as i32;
pub const PW_FLAG_NO_NUMBERS: i32 = bindings::PW_FLAG_NO_NUMBERS as i32;
pub const PW_FLAG_PIN: i32 = bindings::PW_FLAG_PIN as i32;

/// Generate a random password of the given length (1..=256) and flags.
pub fn generate(length: i32, flags: i32) -> Result<String, String> {
    if !(1..=256).contains(&length) {
        return Err(format!("length must be 1-256, got {length}"));
    }

    let mut buf = vec![0u8; (length + 1) as usize];
    let rc = unsafe {
        bindings::pw_generate(
            buf.as_mut_ptr() as *mut c_char,
            length as c_int,
            flags as c_int,
            buf.len() as c_int,
        )
    };

    if rc != PW_OK {
        return Err(format!("pw_generate failed with code {rc}"));
    }

    let cstr = CStr::from_bytes_until_nul(&buf)
        .map_err(|e| format!("invalid NUL-terminated buffer: {e}"))?;
    cstr.to_str()
        .map(|s| s.to_owned())
        .map_err(|e| format!("invalid UTF-8 output: {e}"))
}

/// Generate `count` passwords with the given length and flags.
pub fn generate_many(length: i32, flags: i32, count: usize) -> Result<Vec<String>, String> {
    if count == 0 {
        return Err("count must be >= 1".to_owned());
    }
    let mut results = Vec::with_capacity(count);
    for _ in 0..count {
        results.push(generate(length, flags)?);
    }
    Ok(results)
}

/// Compute Shannon entropy (in bits) for the given length and flags.
pub fn entropy(length: i32, flags: i32) -> f64 {
    unsafe { bindings::pw_entropy(length as c_int, flags as c_int) }
}

/// Return the underlying libpw version string.
pub fn version() -> String {
    unsafe {
        let ptr = bindings::pw_version();
        if ptr.is_null() {
            return String::new();
        }
        CStr::from_ptr(ptr).to_string_lossy().into_owned()
    }
}

/// Reusable password generator configuration.
#[derive(Debug, Clone, Copy)]
pub struct Generator {
    pub length: i32,
    pub flags: i32,
}

impl Generator {
    /// Construct a new `Generator` with boolean character-class options.
    pub fn new(length: i32, no_symbols: bool, no_numbers: bool, pin: bool) -> Self {
        let mut flags = PW_FLAG_NONE;
        if no_symbols {
            flags |= PW_FLAG_NO_SYMBOLS;
        }
        if no_numbers {
            flags |= PW_FLAG_NO_NUMBERS;
        }
        if pin {
            flags |= PW_FLAG_PIN;
        }
        Self { length, flags }
    }

    /// Generate a password using this generator's settings.
    pub fn generate(&self) -> Result<String, String> {
        generate(self.length, self.flags)
    }

    /// Compute entropy in bits for this generator's settings.
    pub fn entropy(&self) -> f64 {
        entropy(self.length, self.flags)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_generate_16() {
        let pw = generate(16, PW_FLAG_NONE).expect("generate(16) should succeed");
        assert_eq!(pw.len(), 16);
    }

    #[test]
    fn test_generate_32() {
        let pw = generate(32, PW_FLAG_NONE).expect("generate(32) should succeed");
        assert_eq!(pw.len(), 32);
    }

    #[test]
    fn test_generate_pin() {
        let pin = generate(6, PW_FLAG_PIN).expect("PIN generate should succeed");
        assert_eq!(pin.len(), 6);
        assert!(pin.chars().all(|c| c.is_ascii_digit()));
    }

    #[test]
    fn test_generate_no_symbols() {
        let pw = generate(20, PW_FLAG_NO_SYMBOLS).expect("NO_SYMBOLS should succeed");
        assert_eq!(pw.len(), 20);
        assert!(pw.chars().all(|c| c.is_ascii_alphanumeric()));
    }

    #[test]
    fn test_generate_many() {
        let list = generate_many(20, PW_FLAG_NONE, 3).expect("generate_many should succeed");
        assert_eq!(list.len(), 3);
        assert!(list.iter().all(|s| s.len() == 20));
    }

    #[test]
    fn test_entropy() {
        let e = entropy(16, PW_FLAG_NONE);
        assert!(e > 90.0 && e < 120.0, "unexpected entropy: {e}");
    }

    #[test]
    fn test_version() {
        let v = version();
        assert!(!v.is_empty());
    }

    #[test]
    fn test_generator_oop() {
        let gen = Generator::new(32, true, false, false);
        let pw = gen.generate().expect("OOP generate should succeed");
        assert_eq!(pw.len(), 32);
        assert!(pw.chars().all(|c| c.is_ascii_alphanumeric()));
        assert!(gen.entropy() > 150.0);
    }

    #[test]
    fn test_invalid_length_zero() {
        assert!(generate(0, PW_FLAG_NONE).is_err());
    }

    #[test]
    fn test_invalid_length_300() {
        assert!(generate(300, PW_FLAG_NONE).is_err());
    }
}
