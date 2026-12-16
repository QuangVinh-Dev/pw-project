use std::env;
use std::path::PathBuf;

fn main() {
    let manifest_dir = PathBuf::from(
        env::var("CARGO_MANIFEST_DIR").expect("CARGO_MANIFEST_DIR not set"),
    );

    let local_build = manifest_dir.join("../../build");
    if local_build.is_dir() {
        let abs_build = local_build
            .canonicalize()
            .expect("failed to canonicalize build directory");
        println!("cargo:rustc-link-search=native={}", abs_build.display());
        if cfg!(any(target_os = "linux", target_os = "macos")) {
            println!("cargo:rustc-link-arg=-Wl,-rpath,{}", abs_build.display());
        }
    }

    println!("cargo:rustc-link-search=native=/usr/local/lib");
    println!("cargo:rustc-link-lib=pw");

    let local_header = manifest_dir.join("../../include/pw.h");
    let header_path = if local_header.exists() {
        local_header
            .canonicalize()
            .expect("failed to canonicalize include/pw.h")
    } else {
        PathBuf::from("/usr/local/include/pw.h")
    };

    println!("cargo:rerun-if-changed={}", header_path.display());

    let bindings = bindgen::Builder::default()
        .header(header_path.to_str().expect("invalid header path"))
        .parse_callbacks(Box::new(bindgen::CargoCallbacks::new()))
        .generate()
        .expect("Unable to generate bindings for pw.h");

    let out_path = manifest_dir.join("src/bindings.rs");
    bindings
        .write_to_file(&out_path)
        .expect("Couldn't write src/bindings.rs");
}
