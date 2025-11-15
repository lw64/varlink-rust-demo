use std::ffi::{CStr, c_char, c_int};

unsafe extern "C" {
    fn vl_server () -> i32;
}


#[unsafe(no_mangle)]
pub extern "C" fn log_error_errno(code: i32, message: *const c_char) {
    unsafe { println!("{}", CStr::from_ptr(message).to_str().unwrap()); }
}

#[unsafe(no_mangle)]
pub extern "C" fn pull_rust(parameters: *const c_char) {
    unsafe { println!("{}", CStr::from_ptr(parameters).to_str().unwrap()); }
}

fn main() {
    println!("Hello, world!");
    unsafe { vl_server(); }
}
