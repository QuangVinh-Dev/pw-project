use pw_native::{entropy, generate, version, Generator, PW_FLAG_NONE, PW_FLAG_PIN};

fn main() {
    println!("libpw version: {}", version());

    let pw = generate(16, PW_FLAG_NONE).expect("failed to generate password");
    println!("Password (16): {pw}");
    println!("Entropy (16): {:.2} bits", entropy(16, PW_FLAG_NONE));

    let pin = generate(6, PW_FLAG_PIN).expect("failed to generate PIN");
    println!("PIN (6): {pin}");

    let gen = Generator::new(32, true, false, false);
    println!("Generator OOP (32, no symbols): {}", gen.generate().unwrap());
    println!("Generator OOP entropy: {:.2} bits", gen.entropy());
}
