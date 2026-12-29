# Fuzzing leggero sul PC (v1.13.1; v1.14.0: fuzz_graph3d): libFuzzer con AddressSanitizer e UBSan bloccante.
# Richiede clang con il runtime di libFuzzer (Ubuntu: libclang-rt-18-dev).
#   CC=clang CXX=clang++ cmake -S tools/fuzz -B build/fuzz -G Ninja -DFXAI_TEST_BOARD=PICO_PLUS_2W
#   cmake --build build/fuzz
#   tools/fuzz/run_fuzz.sh build/fuzz 300      # 300 s per harness
cmake_minimum_required(VERSION 3.16)
project(PicoCalcFXAI_Fuzz LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(FXAI_TEST_BOARD "PICO_PLUS_2W" CACHE STRING "PICO_PLUS_2W o PICO2W")
if(FXAI_TEST_BOARD STREQUAL "PICO_PLUS_2W")
  set(FXAI_BOARD_DEFINE FXAI_BOARD_PICO_PLUS_2W=1)
else()
  set(FXAI_BOARD_DEFINE FXAI_BOARD_PICO2W=1)
endif()
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/fxai_sources.cmake)
add_compile_options(-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -g -O1)
add_link_options(-fsanitize=address,undefined)
add_library(fxai_fuzz_core STATIC ${FXAI_CORE_SOURCES} ${FXAI_ROOT}/src/platform/host/board_host.cpp ${FXAI_ROOT}/src/platform/host/file_disk.cpp)
target_include_directories(fxai_fuzz_core PUBLIC ${FXAI_INCLUDE_DIR} ${FXAI_ROOT}/tests)
target_compile_definitions(fxai_fuzz_core PUBLIC FXAI_VERSION_STRING="${FXAI_VERSION_STRING}" FXAI_FATFS_MKFS=1 ${FXAI_BOARD_DEFINE} ${FXAI_FEATURE_DEFINITIONS}
  LFS_NO_DEBUG=1 LFS_NO_WARN=1 LFS_NO_ERROR=1 LFS_NO_ASSERT=1)
set(FXAI_FUZZERS fuzz_expr fuzz_exactdiff fuzz_workspace fuzz_csv fuzz_pcgraph fuzz_equation fuzz_ui fuzz_graph3d
  fuzz_typedfile fuzz_texteditor                        # v1.15.0
  fuzz_eactivity)                                       # v1.16.0
if("FXAI_SERVICE_INTERP=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_program)                # v1.15.0, solo Pico Plus 2 W
  list(APPEND FXAI_FUZZERS fuzz_libjson fuzz_http fuzz_codestore)   # v1.20.0: LIB, HTTPS, archivio CODE
endif()
if("FXAI_MODE_SPREADSHEET=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_sheet fuzz_link fuzz_modes)   # v1.17.0, solo Pico Plus 2 W
  list(APPEND FXAI_FUZZERS fuzz_sheetui)                # v1.29.0: tasti di Spreadsheet e microSD guasta
endif()
if("FXAI_MODE_PICTUREPLOT=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_pictplot)               # v1.30.0, solo Pico Plus 2 W: formati e tasti di Picture Plot
endif()
if("FXAI_SERVICE_MEMSYS=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_mainmem fuzz_memsys)    # v1.31.0, solo Pico Plus 2 W: .pcmem e voci; tasti di MEMORY, SYSTEM, LINK
endif()
if("FXAI_SERVICE_STATFULL=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_stats)                  # v1.18.0, solo Pico Plus 2 W
endif()
if("FXAI_MODE_DISTRIBUTION=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_dist)                   # v1.32.0, solo Pico Plus 2 W: motore, nucleo e tasti di Distribution
endif()
if("FXAI_MODE_CAS=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_cas)                    # v1.33.0, solo Pico Plus 2 W: calcoli, sezione 0x0118 e tasti del CAS
endif()
if("FXAI_MODE_GEOMETRY=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_geometry)               # v1.19.0, solo Pico Plus 2 W
endif()
if("FXAI_MODE_PYTHON=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_python)                 # v1.17.0, solo Pico Plus 2 W
endif()
if("FXAI_SERVICE_GRAPHPARITY=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_dual)                   # v1.22.1, solo Pico Plus 2 W: Dual Screen di Graph/Table
endif()
if("FXAI_SERVICE_UNITS=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_conversion)             # v1.22.1, solo Pico Plus 2 W: formati e simboli di CONVERSION
endif()
if("FXAI_MODE_RECURSION=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_recursion)              # v1.24.0, solo Pico Plus 2 W: Recursion alla parita'
endif()
if("FXAI_MODE_DYNAGRAPH=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_dyna)                   # v1.26.0, solo Pico Plus 2 W: Dyna Graph alla parita'
endif()
if("FXAI_MODE_CONICGRAPHS=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_conic)                  # v1.27.0, solo Pico Plus 2 W: Conic Graphs alla parita'
endif()
if("FXAI_MODE_FINANCIAL=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_financial)              # v1.28.0, solo Pico Plus 2 W: Financial alla parita'
endif()
if("FXAI_SERVICE_OLDFLASH=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_FUZZERS fuzz_oldflash)               # v1.24.0, solo Pico Plus 2 W: controllo in sola lettura della flash vecchia
endif()
foreach(t ${FXAI_FUZZERS})
  add_executable(${t} ${CMAKE_CURRENT_LIST_DIR}/${t}.cpp)
  target_link_libraries(${t} PRIVATE fxai_fuzz_core)
  target_link_options(${t} PRIVATE -fsanitize=fuzzer)
endforeach()
# v1.20.0: un fuzzer per linguaggio del nucleo condiviso (stesso sorgente, dialetto fisso); v1.21.0: Java
if("FXAI_SERVICE_INTERP=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  foreach(lang c:0 cpp:1 cs:2 java:3)
    string(REPLACE ":" ";" pair ${lang})
    list(GET pair 0 lname)
    list(GET pair 1 lnum)
    add_executable(fuzz_${lname} ${CMAKE_CURRENT_LIST_DIR}/fuzz_lang.cpp)
    target_compile_definitions(fuzz_${lname} PRIVATE FUZZ_DIALECT=${lnum})
    target_link_libraries(fuzz_${lname} PRIVATE fxai_fuzz_core)
    target_link_options(fuzz_${lname} PRIVATE -fsanitize=fuzzer)
  endforeach()
endif()
add_executable(gen_seeds ${CMAKE_CURRENT_LIST_DIR}/gen_seeds.cpp)
target_link_libraries(gen_seeds PRIVATE fxai_fuzz_core)
