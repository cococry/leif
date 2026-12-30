fn main() {
    let mut scenes = cc::Build::new();
    for file in [
        "scenes.h",
        "scenes.c",
        "aligned.c",
        "messy.c",
        "scrolling.h",
        "scrolling.c",
    ] {
        println!("cargo:rerun-if-changed=../{file}");
        if file.ends_with(".c") {
            scenes.file(format!("../{file}"));
        }
    }

    scenes.compile("scenes");
    let target = std::env::var("CARGO_TARGET_DIR").unwrap();
    println!("cargo:rustc-link-search=native={target}/layer");
    println!("cargo:rustc-link-lib=gpui_timer");
    println!("cargo:rustc-link-arg=-Wl,--wrap=dlsym");
}
