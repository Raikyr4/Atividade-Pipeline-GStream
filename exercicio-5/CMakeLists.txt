cmake_minimum_required(VERSION 3.16)
project(exercicio_5_streaming_gui LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Linux: GTK 3 por padrao (preferencia do enunciado). -DUSAR_GTK4=ON usa GTK 4.
# Windows: use scripts/compilar.ps1 (SDK MinGW do GStreamer, que traz GTK 4).
option(USAR_GTK4 "Compilar a interface com GTK 4" OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GST REQUIRED IMPORTED_TARGET gstreamer-1.0>=1.18)
if(USAR_GTK4)
    pkg_check_modules(GTK REQUIRED IMPORTED_TARGET gtk4)
else()
    pkg_check_modules(GTK REQUIRED IMPORTED_TARGET gtk+-3.0)
endif()

# Funcoes de construcao e controle das pipelines, compartilhadas pelos dois programas.
add_library(pipeline STATIC src/pipeline.c)
target_link_libraries(pipeline PUBLIC PkgConfig::GST)

add_executable(servidor src/servidor.c)
target_link_libraries(servidor PRIVATE pipeline PkgConfig::GTK)

add_executable(cliente src/cliente.c)
target_link_libraries(cliente PRIVATE pipeline PkgConfig::GTK)

add_executable(teste_pipeline src/teste_pipeline.c)
target_link_libraries(teste_pipeline PRIVATE pipeline)

foreach(alvo pipeline servidor cliente teste_pipeline)
    target_compile_options(${alvo} PRIVATE -Wall -Wextra)
endforeach()
