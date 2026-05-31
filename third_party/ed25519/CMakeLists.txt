cmake_minimum_required(VERSION 3.15)
project(signalstudio_ed25519 LANGUAGES C)

add_library(signalstudio_ed25519 STATIC
    src/add_scalar.c
    src/fe.c
    src/ge.c
    src/key_exchange.c
    src/keypair.c
    src/sc.c
    src/seed.c
    src/sha512.c
    src/sign.c
    src/verify.c
)

target_include_directories(signalstudio_ed25519 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
set_target_properties(signalstudio_ed25519 PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON)
