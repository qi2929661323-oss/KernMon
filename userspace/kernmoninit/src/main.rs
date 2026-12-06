#![no_main]

mod init;

use std::ffi::{CStr, CString};

use rustix::{cstr, runtime::execve};
/// # Safety
/// This is the entry point of the program
/// We cannot use the main because rust will abort if we don't have std{in/out/err}
/// https://github.com/rust-lang/rust/blob/3071aefdb2821439e2e6f592f41a4d28e40c1e79/library/std/src/sys/unix/mod.rs#L80
/// So we use the C main function and call rust code from there
#[unsafe(no_mangle)]
pub unsafe extern "C" fn main(_argc: i32, argv: *const *const u8, envp: *const *const u8) -> i32 {
    let _ = init::init();

    // Carry the bringup state across the exec into the real init. Every path we
    // could write got replaced by the read-only system image before anything
    // could read it, and SELinux closes the rest. /proc/1/cmdline stays readable
    // from the shell domain, so the value rides along as an init argument.
    let mut args: Vec<CString> = Vec::new();
    let mut cursor = argv;
    while !unsafe { *cursor }.is_null() {
        args.push(unsafe { CStr::from_ptr(*cursor as *const _) }.to_owned());
        cursor = unsafe { cursor.offset(1) };
    }

    if let Some(state) = init::take_bringup_debug()
        && let Ok(extra) = CString::new(format!("androidboot.kernmon_dbg={state}"))
    {
        args.push(extra);
    }

    // CString::as_ptr() hands back *const c_char, which is *const i8 here, so the
    // cast to *const u8 is required even though clippy calls it unnecessary.
    #[allow(clippy::unnecessary_cast)]
    let mut patched_argv: Vec<*const u8> = args
        .iter()
        .map(|arg| arg.as_ptr() as *const u8)
        .collect();
    patched_argv.push(std::ptr::null());

    unsafe {
        execve(cstr!("/init"), patched_argv.as_ptr(), envp);
    }
    0
}
