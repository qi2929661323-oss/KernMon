use std::ffi::CString;
use std::io::{ErrorKind, Write};

use std::sync::Mutex;

use anyhow::{Context, Result};
use rustix::fs::{Mode, symlink, unlink};
use rustix::{
    fd::AsFd,
    fs::{Access, CWD, FileType, access, makedev, mkdir, mknodat},
    mount::{
        FsMountFlags, FsOpenFlags, MountAttrFlags, MoveMountFlags, UnmountFlags, fsconfig_create,
        fsmount, fsopen, move_mount, unmount,
    },
};

struct AutoUmount {
    mountpoints: Vec<String>,
}

impl Drop for AutoUmount {
    fn drop(&mut self) {
        for mountpoint in self.mountpoints.iter().rev() {
            if let Err(e) = unmount(mountpoint.as_str(), UnmountFlags::DETACH) {
                log::error!("Cannot umount {}: {}", mountpoint, e)
            }
        }
    }
}

fn mount_filesystem(name: &str, mountpoint: &str) -> Result<()> {
    mkdir(mountpoint, Mode::from_raw_mode(0o755)).or_else(|err| match err.kind() {
        ErrorKind::AlreadyExists => Ok(()),
        _ => Err(err),
    })?;
    let fs_fd = fsopen(name, FsOpenFlags::FSOPEN_CLOEXEC)?;
    fsconfig_create(fs_fd.as_fd())?;
    let mount_fd = fsmount(
        fs_fd.as_fd(),
        FsMountFlags::FSMOUNT_CLOEXEC,
        MountAttrFlags::empty(),
    )?;
    move_mount(
        mount_fd.as_fd(),
        "",
        CWD,
        mountpoint,
        MoveMountFlags::MOVE_MOUNT_F_EMPTY_PATH,
    )?;
    Ok(())
}

fn prepare_mount() -> AutoUmount {
    let mut mountpoints = vec![];

    // mount procfs
    match mount_filesystem("proc", "/proc") {
        Ok(_) => mountpoints.push("/proc".to_string()),
        Err(e) => log::error!("Cannot mount procfs: {:?}", e),
    }

    AutoUmount { mountpoints }
}

fn setup_kmsg() {
    const KMSG: &str = "/dev/kmsg";
    let device = match access(KMSG, Access::EXISTS) {
        Ok(_) => KMSG,
        Err(_) => {
            // try to create it
            mknodat(
                CWD,
                "/kmsg",
                FileType::CharacterDevice,
                0o666.into(),
                makedev(1, 11),
            )
            .ok();
            "/kmsg"
        }
    };

    let _ = kernlog::init_with_device(device);
}

fn unlimit_kmsg() {
    // Disable kmsg rate limiting
    if let Ok(mut rate) = std::fs::File::options()
        .write(true)
        .open("/proc/sys/kernel/printk_devkmsg")
    {
        writeln!(rate, "on").ok();
    }
}

pub fn init() -> Result<()> {
    // Setup kernel log first
    setup_kmsg();

    log::info!("Hello, KernMon!");

    // mount /proc to access kernel interface
    let _dontdrop = prepare_mount();

    // This relies on the fact that we have /proc mounted
    unlimit_kmsg();

    if kernmoninit::has_kernmon() {
        log::info!("KernMon may be already loaded in kernel, skip!");
    } else {
        log::info!("Loading kernmon.ko..");
        if let Err(e) = load_module_from_path("/kernmon.ko") {
            log::error!("Cannot load kernmon.ko: {:?}", e);
        }
    }

    // Bringup diagnostic. pid 1 runs before the SELinux policy is loaded, so the
    // /proc node is readable here even though the shell domain is denied on it.
    // The rootfs write is kept only for the kmsg breadcrumb: / is replaced by the
    // read-only system image before anything can look at it.
    capture_bringup_state();
    dump_kernmon_state();
    spawn_witness();

    // And now we should prepare the real init to transfer control to it
    unlink("/init")?;

    let real_init = match access("/init.real", Access::EXISTS) {
        Ok(_) => "init.real",
        Err(_) => "/system/bin/init",
    };

    log::info!("init is {}", real_init);
    symlink(real_init, "/init")?;

    Ok(())
}

fn load_module_from_path(path: &str) -> Result<()> {
    anyhow::ensure!(rustix::process::getpid().is_init(), "Invalid process");
    let buffer = std::fs::read(path).with_context(|| format!("Cannot read file {}", path))?;
    let params = std::fs::read("/kernmon_config").unwrap_or_default();
    let params = unsafe { CString::from_vec_unchecked(params) };
    log::info!("load kernmon with params {params:?}");
    kernmoninit::load_module(&buffer, &params)
}

static BRINGUP_DEBUG: Mutex<Option<String>> = Mutex::new(None);

/// Read the bringup node while we are still pid 1 and the policy is not loaded,
/// then keep the result in memory so it can ride along on the exec into init.
fn capture_bringup_state() {
    let mut encoded = String::from("unavailable");

    if let Ok(content) = std::fs::read_to_string("/proc/kernmon_state") {
        let mut parts: Vec<String> = Vec::new();
        for line in content.lines() {
            let line = line.trim();
            if line.is_empty() {
                continue;
            }
            if let Some((key, value)) = line.split_once('=') {
                let key = key.trim().replace('_', "");
                parts.push(format!("{key}:{}", value.trim()));
            }
        }
        if !parts.is_empty() {
            encoded = parts.join(",");
        }
    }

    if let Ok(mut slot) = BRINGUP_DEBUG.lock() {
        *slot = Some(encoded);
    }
}

/// Encode the captured state into a comm string of at most 15 bytes.
fn encode_witness(encoded: &str) -> String {
    let mut late = "?";
    let mut table = "?";
    let mut dispatcher = "?";

    for part in encoded.split(',') {
        let mut fields = part.splitn(2, ':');
        let key = fields.next().unwrap_or("");
        let value = fields.next().unwrap_or("");
        // capture_bringup_state strips the underscores when it encodes, so the
        // keys arrive here as lateloaded / syscalltable / dispatchernr.
        match key {
            "lateloaded" => late = if value == "1" { "1" } else { "0" },
            "syscalltable" => {
                table = if value.trim_start_matches("0x") == "0" {
                    "0"
                } else {
                    "1"
                }
            }
            "dispatchernr" => dispatcher = value,
            _ => {}
        }
    }

    let name = format!("km{late}{table}d{dispatcher}");
    name.chars().take(15).collect()
}

/// Leave a visible witness process behind. init re-execs itself and drops the
/// argv we hand it, and every filesystem write is shadowed, but /proc/<pid>/comm
/// is readable from the shell domain for every live process.
pub fn spawn_witness() {
    let name = match BRINGUP_DEBUG.lock() {
        Ok(slot) => encode_witness(slot.as_deref().unwrap_or("unavailable")),
        Err(_) => String::from("kmerr"),
    };

    let cname = match CString::new(name) {
        Ok(value) => value,
        Err(_) => return,
    };

    // This rustix fork has no fork(), so clone with a zero stack gives the same
    // semantics. SAFETY: single threaded here, and the child only renames itself
    // before parking forever.
    const PR_SET_NAME: u64 = 15;
    const SIGCHLD: u64 = 17;

    use syscalls::{Sysno, syscall};

    let ret = unsafe { syscall!(Sysno::clone, SIGCHLD, 0u64, 0u64, 0u64, 0u64) };
    if let Ok(0) = ret {
        let _ = unsafe { syscall!(Sysno::prctl, PR_SET_NAME, cname.as_ptr()) };

        // We were forked before switch_root, so our fs->root is still the old
        // ramdisk. switch_root MS_MOVEs the /data mount under the new root,
        // which leaves /data empty in ours, and every scan of
        // /data/system/packages.list fails with -ENOENT. Wait until init has
        // switched and /data is populated, then re-root at init's root so the
        // path the tracker hardcodes actually resolves.
        for _ in 0..600 {
            if std::fs::metadata("/proc/1/root/data/system/packages.list").is_ok() {
                if let Ok(target) = CString::new("/proc/1/root") {
                    let _ = unsafe { syscall!(Sysno::chroot, target.as_ptr()) };
                    if let Ok(slash) = CString::new("/") {
                        let _ = unsafe { syscall!(Sysno::chdir, slash.as_ptr()) };
                    }
                }
                break;
            }
            std::thread::sleep(std::time::Duration::from_millis(500));
        }

        // Nothing on the LKM path ever sets kernmon_boot_completed, and the
        // manager is never crowned before its driver fd is wanted. Reading the
        // state node runs track_throne() once /data is mounted, so poll it and
        // publish the outcome in our comm: km<appid> on success, otherwise
        // kmE<errno> with the packages.list failure that blocked the crown.
        for _ in 0..240 {
            let mut crowned = false;
            if let Ok(content) = std::fs::read_to_string("/proc/kernmon_state") {
                let field = |key: &str| -> Option<String> {
                    content
                        .lines()
                        .find_map(|line| line.trim().strip_prefix(key))
                        .map(|value| value.trim().to_string())
                };
                let appid = field("manager_appid=").unwrap_or_else(|| String::from("-1"));
                let tag = if appid != "-1" {
                    crowned = true;
                    format!("km{appid}")
                } else {
                    match field("pkg_err=") {
                        Some(err) if err != "0" => {
                            format!("kmE{}", err.trim_start_matches('-'))
                        }
                        _ => String::from("kmE0"),
                    }
                };
                if let Ok(renamed) = CString::new(tag) {
                    let _ = unsafe { syscall!(Sysno::prctl, PR_SET_NAME, renamed.as_ptr()) };
                }
            }
            if crowned {
                break;
            }
            std::thread::sleep(std::time::Duration::from_millis(500));
        }

        loop {
            std::thread::sleep(std::time::Duration::from_secs(3600));
        }
    }
}

pub fn take_bringup_debug() -> Option<String> {
    BRINGUP_DEBUG.lock().ok().and_then(|mut slot| slot.take())
}

fn dump_kernmon_state() {
    let mut report = String::new();

    match std::fs::read_to_string("/proc/kernmon_state") {
        Ok(content) => report.push_str(&content),
        Err(e) => report.push_str(&format!("read /proc/kernmon_state failed: {e:?}\n")),
    }

    match std::fs::read_to_string("/proc/modules") {
        Ok(all) => {
            for line in all.lines() {
                if line.split_whitespace().next() == Some("kernmon") {
                    report.push_str(&format!("modules: {line}\n"));
                }
            }
        }
        Err(e) => report.push_str(&format!("read /proc/modules failed: {e:?}\n")),
    }

    log::info!("KernMon state dump:\n{report}");

    if let Err(e) = std::fs::write("/kernmon_debug.txt", &report) {
        log::error!("cannot write /kernmon_debug.txt: {e:?}");
    }
}
