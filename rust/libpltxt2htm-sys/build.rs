use std::path::{Path, PathBuf};
use std::process::Command;

fn profile_mode() -> &'static str {
    if std::env::var("PROFILE")
        .map(|v| v == "release")
        .unwrap_or(false)
    {
        "release"
    } else {
        "debug"
    }
}

fn static_lib_name(_target: &str) -> &'static str {
    "pltxt2htm"
}

fn try_run_cmake(c_root: &Path, out_dir: &Path) -> Result<String, String> {
    let install_dir = out_dir.join("pltxt2htm-install");
    let build_dir = c_root.join("build-cargo");

    // Clean any existing build dir
    let _ = std::fs::remove_dir_all(&build_dir);

    let mut cmake_cmd = Command::new("cmake");
    cmake_cmd
        .arg("-S")
        .arg(c_root)
        .arg("-B")
        .arg(&build_dir)
        .arg("-G")
        .arg("Ninja");

    let mode = profile_mode();
    cmake_cmd.arg("-DCMAKE_BUILD_TYPE=".to_owned() + mode);

    if std::env::var("CARGO_CFG_TARGET_ENV").as_deref() == Ok("msvc") {
        let target_features = std::env::var("CARGO_CFG_TARGET_FEATURE").unwrap_or_default();
        let runtime_library = if target_features
            .split(',')
            .any(|feature| feature == "crt-static")
        {
            "MultiThreaded"
        } else {
            "MultiThreadedDLL"
        };
        cmake_cmd.arg("-DCMAKE_MSVC_RUNTIME_LIBRARY=".to_owned() + runtime_library);
    }

    // Pass toolchain if CXX is set (e.g., cross-compilation via cargo)
    if let Ok(cxx) = std::env::var("CXX") {
        cmake_cmd.arg("-DCMAKE_CXX_COMPILER=".to_owned() + &cxx);
    }

    let config_status = cmake_cmd
        .status()
        .map_err(|e| format!("failed to invoke cmake: {e}"))?;
    if !config_status.success() {
        return Err("cmake configure failed".to_owned());
    }

    let build_status = Command::new("cmake")
        .arg("--build")
        .arg(&build_dir)
        .arg("-v")
        .status()
        .map_err(|e| format!("failed to invoke cmake --build: {e}"))?;
    if !build_status.success() {
        return Err("cmake build failed".to_owned());
    }

    let install_status = Command::new("cmake")
        .arg("--install")
        .arg(&build_dir)
        .arg("--prefix")
        .arg(&install_dir)
        .status()
        .map_err(|e| format!("failed to invoke cmake --install: {e}"))?;
    if !install_status.success() {
        return Err("cmake install failed".to_owned());
    }

    let stacktrace_lib = std::fs::read_to_string(build_dir.join("stacktrace-library.txt"))
        .map_err(|e| format!("failed to read CMake stacktrace library: {e}"))?;

    // Clean up build dir
    let _ = std::fs::remove_dir_all(&build_dir);

    println!(
        "cargo:rustc-link-search=native={}",
        install_dir.join("lib").display()
    );
    Ok(stacktrace_lib)
}

fn fallback_build_by_cc(c_root: &Path, out_dir: &Path) -> String {
    let mut build = cc::Build::new();
    build
        .cpp(true)
        .std("c++23")
        .file(c_root.join("src/pltxt2htm.cc"))
        .include(c_root.join("include"))
        .include("../../include")
        .warnings(false);

    if std::env::var_os("CXX").is_none() {
        for cxx in [
            "clang++",
            "g++",
            "c++",
            "clang++-22",
            "clang++-21",
            "clang++-20",
            "g++-16",
            "g++-15",
            "g++-14",
        ] {
            if Command::new(cxx).arg("--version").status().is_ok() {
                build.compiler(cxx);
                println!("cargo:warning=Using C++ compiler fallback: {cxx}");
                break;
            }
        }
    }

    if profile_mode() == "release" {
        build.define("NDEBUG", None);
    }

    build.compile("pltxt2htm");
    let compiler = build.get_compiler();
    if compiler.is_like_msvc() {
        return String::new();
    }

    // Archive-only toolchains without stacktrace need no executable probe.
    let macros = compiler
        .to_command()
        .args(["-E", "-dM", "../../cmake/stacktrace_probe.cc"])
        .output()
        .expect("cannot preprocess the stacktrace probe");
    if macros.status.success()
        && !String::from_utf8_lossy(&macros.stdout).contains("#define __cpp_lib_stacktrace ")
    {
        return String::new();
    }

    // Use the same link-only probe as CMake, including when cross-compiling.
    for lib in ["", "stdc++exp", "stdc++_libbacktrace"] {
        let mut cmd = compiler.to_command();
        cmd.arg("../../cmake/stacktrace_probe.cc")
            .arg("-o")
            .arg(out_dir.join("stacktrace-probe"));
        if !lib.is_empty() {
            cmd.arg(format!("-l{lib}"));
        }
        if cmd.output().is_ok_and(|output| output.status.success()) {
            return lib.to_owned();
        }
    }
    panic!("cannot link the C++23 stacktrace probe");
}

fn main() {
    let c_root = PathBuf::from("..").join("..").join("c");
    println!(
        "cargo:rerun-if-changed={}",
        c_root.join("src/pltxt2htm.cc").display()
    );
    println!(
        "cargo:rerun-if-changed={}",
        c_root.join("include/pltxt2htm.h").display()
    );
    println!(
        "cargo:rerun-if-changed={}",
        c_root.join("include/push_macros.h").display()
    );
    println!("cargo:rerun-if-changed=../../include/pltxt2htm");
    println!("cargo:rerun-if-changed=../../cmake");
    println!("cargo:rerun-if-changed=../../c/CMakeLists.txt");

    let out_dir = PathBuf::from(std::env::var("OUT_DIR").expect("OUT_DIR is not set"));

    let stacktrace_lib = match try_run_cmake(&c_root, &out_dir) {
        Ok(lib) => lib,
        Err(reason) => {
            println!("cargo:warning=Using cc-rs fallback because {reason}");
            fallback_build_by_cc(&c_root, &out_dir)
        }
    };

    let target = std::env::var("TARGET").unwrap_or_default();
    println!("cargo:rustc-link-lib=static={}", static_lib_name(&target));

    if !stacktrace_lib.is_empty() {
        println!("cargo:rustc-link-lib={stacktrace_lib}");
    }
    if target.contains("msvc") {
        return;
    }
    let stdlib =
        if target.contains("apple") || target.contains("freebsd") || target.contains("openbsd") {
            "c++"
        } else {
            "stdc++"
        };
    println!("cargo:rustc-link-lib={stdlib}");
}
