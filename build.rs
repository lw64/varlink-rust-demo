fn main() {
    let library = pkg_config::probe_library("libsystemd").unwrap();

    cc::Build::new().file("src/varlink.c").compile("varlink");
}
