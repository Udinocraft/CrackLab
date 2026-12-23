cmake_minimum_required(VERSION 3.10)
project(CrackLab C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

# Biblioteca de referencia do Argon2 (CC0 / Apache-2.0)
add_library(argon2 STATIC
        third_party/argon2/src/argon2.c
        third_party/argon2/src/core.c
        third_party/argon2/src/encoding.c
        third_party/argon2/src/ref.c
        third_party/argon2/src/thread.c
        third_party/argon2/src/blake2/blake2b.c
)
target_include_directories(argon2 PUBLIC third_party/argon2/include PRIVATE third_party/argon2/src)
target_link_libraries(argon2 PRIVATE Threads::Threads)

# Servidor do jogo: back-end em C + interface web (pasta web/)
add_executable(cracklab
        Servidor.c
        Http.c Http.h
        Api.c Api.h
        Json.c Json.h
        Utf8.c Utf8.h
        Config.c Config.h
        Placar.c Placar.h
        Hash.c Hash.h
        Sha256.c Sha256.h
        Aleatorio.c Aleatorio.h
        ForcaBruta.c ForcaBruta.h
        SqlSim.c SqlSim.h
        DosSim.c DosSim.h
        EngSocial.c EngSocial.h
        AdminSim.c AdminSim.h
)
target_compile_definitions(cracklab PRIVATE CRACKLAB_WEB_DIR="${CMAKE_CURRENT_SOURCE_DIR}/web")
target_link_libraries(cracklab PRIVATE argon2 Threads::Threads m)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cracklab PRIVATE -Wall -Wextra)
endif()
