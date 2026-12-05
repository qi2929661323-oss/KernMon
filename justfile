alias bk := build_kernmond
alias bm := build_manager

build_kernmond:
    cross build --target aarch64-linux-android --release

build_manager: build_kernmond
    cp target/aarch64-linux-android/release/kernmond manager/app/src/main/jniLibs/arm64-v8a/libkernmond.so
    cd manager && ./gradlew aDebug

clippy:
    cargo fmt
    cross clippy --target aarch64-linux-android --release
