# Host build: portable core library, unit/integration tests and the screenshot simulator.
#   FXAI_TEST_BOARD=PICO_PLUS_2W (default, main target) or PICO2W selects the
#   board profile (persistent limits, flash layout, PSRAM capability); the
#   memory pools are simulated by the tests that need them.
cmake_minimum_required(VERSION 3.16)
project(PicoCalcFXAI_Host LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(FXAI_SANITIZE "Build host tests with AddressSanitizer and UBSan" OFF)
option(FXAI_TSAN "Build the multi-threaded allocator tests with ThreadSanitizer" OFF)
set(FXAI_TEST_BOARD "PICO_PLUS_2W" CACHE STRING "Board profile of the host build: PICO_PLUS_2W or PICO2W")
set_property(CACHE FXAI_TEST_BOARD PROPERTY STRINGS PICO_PLUS_2W PICO2W)
if(FXAI_TEST_BOARD STREQUAL "PICO_PLUS_2W")
  set(FXAI_BOARD_DEFINE FXAI_BOARD_PICO_PLUS_2W=1)
elseif(FXAI_TEST_BOARD STREQUAL "PICO2W")
  set(FXAI_BOARD_DEFINE FXAI_BOARD_PICO2W=1)
else()
  message(FATAL_ERROR "FXAI_TEST_BOARD must be PICO_PLUS_2W or PICO2W")
endif()
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/fxai_sources.cmake)

add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wall> $<$<COMPILE_LANGUAGE:CXX>:-Wextra> $<$<COMPILE_LANGUAGE:CXX>:-Werror>)
if(FXAI_SANITIZE)
  # v1.13.1: UBSan si ferma al primo comportamento indefinito (prima lo stampava e
  # il test risultava superato).
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined)
endif()
find_package(Threads REQUIRED)

add_library(fxai_core STATIC ${FXAI_CORE_SOURCES})
target_include_directories(fxai_core PUBLIC ${FXAI_INCLUDE_DIR})
target_compile_definitions(fxai_core PUBLIC FXAI_VERSION_STRING="${FXAI_VERSION_STRING}" FXAI_FATFS_MKFS=1
  ${FXAI_BOARD_DEFINE} ${FXAI_FEATURE_DEFINITIONS} LFS_NO_DEBUG=1 LFS_NO_WARN=1 LFS_NO_ERROR=1 LFS_NO_ASSERT=1)
target_link_libraries(fxai_core PUBLIC Threads::Threads)

add_library(fxai_host_board STATIC ${FXAI_ROOT}/src/platform/host/board_host.cpp ${FXAI_ROOT}/src/platform/host/file_disk.cpp)
target_link_libraries(fxai_host_board PUBLIC fxai_core)

enable_testing()
set(FXAI_TESTS
  expression_test exact_test run_matrix_test architecture_test editor_test math_engine_test storage_test app_test apps_flow_test solvers_test statistics_test dist_math_test ai_test
  graph_engine_test graph_solve_test graph_file_test graph_app_test sd_fatfs_test graph_verify_test table_test
  graphics_smoke font_smoke animation_smoke cheatsheet_smoke vpam_ast_smoke
  # v1.9.0: memory architecture, PSRAM, internal flash, 3D, board profiles
  mem_pools_smoke psram_selftest_smoke limits_smoke internal_fs_test graphics_memory_test graph3d_test
  board_profile_test system_diag_test
  # v1.10.0: matrici/vettori/liste nel parser, editor (Math/Line, CLIP, parentesi, errori), editor MAT/VCT
  matrix_test editor_v110_test
  # v1.11.0: List 1-26 e CSV, calcolo (simboli ingegneristici, Simp, Base-N), Run-Matrix (Line, MatAns, comandi grafici)
  lists_csv_test calc_v111_test run_matrix_v111_test
  # v1.12.0: EQUATION (SIML, POLY, SOLVER, VARS › EQUATION, record v8)
  equation_v112_test
  # v1.13.0: completamento di Run-Matrix (calcolo, Run-Matrix e workspace v9, comandi grafici, editor)
  calc_v112_test run_matrix_v112_test graph_cmd_v112_test editor_v112_test
  # v1.13.1: versione di correzione (un gruppo per errore di docs/reports/ERRORI_v1.13.1.md)
  fixes_v1131_test
  # v1.14.0: completamento di 3D Graph (modelli, G-Solve, TRACE, V-Window, Setup, record v10)
  graph3d_v114_test
  # v1.15.0: fondamenta comuni (record v11, file tipizzati, guscio, editor di testo, StepTask)
  workspace_v115_test typed_files_test mode_shell_test text_editor_test step_task_test
  # v1.16.0: eActivity (entrambe le schede)
  eactivity_test
  # v1.22.1: migrazione dai record reali della v1.22.0 e ritorno alla v1.22.0 (entrambe le schede)
  workspace_v1221_test)
# v1.15.0: servizi solo della Pimoroni Pico Plus 2 W (grafico 2D, BindingResolver, interprete)
if("FXAI_SERVICE_GRAPH2D=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS graph2d_test)
endif()
if("FXAI_SERVICE_BINDING=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS binding_test)
endif()
if("FXAI_SERVICE_INTERP=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS program_core_test program_lang_test code_store_test lib_manager_test)
endif()
# v1.17.0: nuclei e flussi delle modalita' Base, record v12 (solo Pimoroni Pico Plus 2 W)
if("FXAI_MODE_SPREADSHEET=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS base_modes_test base_flow_test workspace_v117_test)
  # v1.29.0: Spreadsheet alla parita' del capitolo 9 (nucleo con il riferimento Python
  # indipendente, solo Pimoroni Pico Plus 2 W)
  list(APPEND FXAI_TESTS spreadsheet_test spreadsheet_flow_test)
endif()
# v1.24.0: Recursion alla parita' delle sezioni 5-45...5-49 (nucleo con il riferimento
# Python indipendente e flusso dei tasti, solo Pimoroni Pico Plus 2 W)
if("FXAI_MODE_RECURSION=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS recursion_test recursion_flow_test)
endif()
# v1.26.0: Dyna Graph alla parita' delle sezioni 5-42...5-44 (nucleo con il riferimento
# Python indipendente e flusso dei tasti, solo Pimoroni Pico Plus 2 W)
if("FXAI_MODE_DYNAGRAPH=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS dyna_test dyna_flow_test)
endif()
# v1.27.0: Conic Graphs alla parita' (5-48/5-49, 5-59...5-61, Modify 5-36...5-38; nucleo con
# il riferimento Python indipendente, solo Pimoroni Pico Plus 2 W)
if("FXAI_MODE_CONICGRAPHS=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS conic_test conic_flow_test)
endif()
# v1.28.0: Financial alla parita' del capitolo 7 (nucleo con il riferimento Python
# indipendente, solo Pimoroni Pico Plus 2 W)
if("FXAI_MODE_FINANCIAL=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS financial_test financial_flow_test)
endif()
# v1.32.0: Distribution alla parita' del capitolo 18 (solo Pimoroni Pico Plus 2 W; i valori di
# dist_math_test e distribution_test vengono da tools/dist_reference.py, con mpmath e scipy)
if("FXAI_MODE_DISTRIBUTION=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS distribution_test distribution_flow_test)
endif()
# v1.30.0: Picture Plot alla parita' del capitolo 15 (nucleo con il riferimento Python
# indipendente, solo Pimoroni Pico Plus 2 W)
if("FXAI_MODE_PICTUREPLOT=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS picture_plot_test picture_plot_flow_test)
endif()
# v1.31.0: Memory, System e Link alla parita' dei capitoli 11-13 (nucleo e flusso dei tasti,
# solo Pimoroni Pico Plus 2 W)
if("FXAI_SERVICE_MEMSYS=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS memory_manager_test system_manager_test link_v2_test memory_flow_test system_flow_test link_flow_test)
endif()
# v1.18.0: Statistics alla parita' del capitolo 6 (flusso dell'interfaccia, solo Pimoroni Pico Plus 2 W)
if("FXAI_SERVICE_STATFULL=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS statistics_flow_test)
endif()
# v1.19.0: Geometry alla parita' del capitolo 14 (nucleo puro e flusso, solo Pimoroni Pico Plus 2 W)
if("FXAI_MODE_GEOMETRY=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS geometry_test geometry_flow_test)
  # v1.25.0: geometria analitica del piano (nucleo, definizioni legate, misure e formule)
  list(APPEND FXAI_TESTS geometry_analytic_test geometry_v125_flow_test)
endif()
# v1.25.0: matematica comune delle coniche (Conic Graphs e Geometry, solo Pimoroni Pico Plus 2 W)
if("FXAI_SERVICE_CONICMATH=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS conic_math_test)
  if("FXAI_MODE_GEOMETRY=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
    list(APPEND FXAI_TESTS geometry_conic_test geometry_conic_flow_test geometry_conic_measure_test)
  endif()
endif()
# v1.22.1: CONVERSION completo con l'unica tabella delle unita' (solo Pimoroni Pico Plus 2 W)
if("FXAI_SERVICE_UNITS=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS conversion_v114_test)
endif()
# v1.22.1: catalogo unico delle costanti (CODATA 2022, SI 2019, IAU; solo Pimoroni Pico Plus 2 W)
if("FXAI_SERVICE_PHYSCONST=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS physical_constants_test)
endif()
# v1.22.1: Graph e Table alla parita' completa (dal branch della v1.18.0; solo Pimoroni Pico Plus 2 W)
if("FXAI_SERVICE_GRAPHPARITY=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS graph_v118_test table_v118_test workspace_v118_test)
endif()
# v1.23.0: file dell'utente solo sulla microSD, record senza SD (solo Pimoroni Pico Plus 2 W).
# v1.24.0: controllo in sola lettura della flash delle versioni <= v1.22.1 (la migrazione
# della v1.23.0 e i suoi test non ci sono piu').
if("FXAI_SERVICE_OLDFLASH=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  list(APPEND FXAI_TESTS storage_split_test old_flash_test)
endif()
# v1.17.0: Link, prova di andata e ritorno con lo strumento per il PC (Python)
if("FXAI_MODE_LINK=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  add_executable(link_peer ${CMAKE_CURRENT_LIST_DIR}/link_peer.cpp)
  target_link_libraries(link_peer PRIVATE fxai_core)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME link_tool_test COMMAND ${Python3_EXECUTABLE} ${FXAI_ROOT}/tools/test_picocalc_link.py $<TARGET_FILE:link_peer>)
  endif()
endif()

# v1.20.0: le librerie della cartella libraries/ installate ed eseguite
if("FXAI_SERVICE_INTERP=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  add_executable(libraries_test ${CMAKE_CURRENT_LIST_DIR}/libraries_test.cpp)
  target_link_libraries(libraries_test PRIVATE fxai_core fxai_host_board)
  target_include_directories(libraries_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  target_compile_definitions(libraries_test PRIVATE FXAI_LIBRARIES_DIR="${FXAI_ROOT}/libraries" FXAI_EXAMPLES_DIR="${FXAI_ROOT}/docs/examples/program")
  add_test(NAME libraries_test COMMAND libraries_test)
  if("FXAI_MODE_PROGRAM=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
    add_executable(program_flow_test ${CMAKE_CURRENT_LIST_DIR}/program_flow_test.cpp)
    target_link_libraries(program_flow_test PRIVATE fxai_core fxai_host_board)
    target_include_directories(program_flow_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})
    target_compile_definitions(program_flow_test PRIVATE FXAI_LIBRARIES_DIR="${FXAI_ROOT}/libraries")
    add_test(NAME program_flow_test COMMAND program_flow_test)
  endif()
  # corpus di programmi con le uscite di gcc, g++ e mcs/mono (tools/program_corpus_ref.py)
  add_executable(program_corpus_test ${CMAKE_CURRENT_LIST_DIR}/program_corpus_test.cpp)
  target_link_libraries(program_corpus_test PRIVATE fxai_core fxai_host_board)
  target_include_directories(program_corpus_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  target_compile_definitions(program_corpus_test PRIVATE FXAI_CORPUS_DIR="${FXAI_ROOT}/tests/program_corpus")
  add_test(NAME program_corpus_test COMMAND program_corpus_test)
  # v1.21.0 (QJ28): tabelle del JDK per Java (tools/java_ref_tables.py)
  add_executable(program_java_ref_test ${CMAKE_CURRENT_LIST_DIR}/program_java_ref_test.cpp)
  target_link_libraries(program_java_ref_test PRIVATE fxai_core fxai_host_board)
  target_include_directories(program_java_ref_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  target_compile_definitions(program_java_ref_test PRIVATE FXAI_JAVA_REF_DIR="${FXAI_ROOT}/tests/program_java_ref")
  add_test(NAME program_java_ref_test COMMAND program_java_ref_test)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_FOUND)
    add_test(NAME libraries_index_test COMMAND ${Python3_EXECUTABLE} ${FXAI_ROOT}/tools/libraries.py check ${FXAI_ROOT}/libraries)
  endif()
endif()
# v1.22.0: Python alla parita' del capitolo 17 (nucleo, moduli in Python generati, corpus contro CPython)
if("FXAI_MODE_PYTHON=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  add_executable(python_test ${CMAKE_CURRENT_LIST_DIR}/python_test.cpp)
  target_link_libraries(python_test PRIVATE fxai_core fxai_host_board)
  target_include_directories(python_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  target_compile_definitions(python_test PRIVATE FXAI_PYTHON_CORPUS_DIR="${FXAI_ROOT}/tests/python_corpus")
  add_test(NAME python_test COMMAND python_test)
  add_executable(python_flow_test ${CMAKE_CURRENT_LIST_DIR}/python_flow_test.cpp)
  target_link_libraries(python_flow_test PRIVATE fxai_core fxai_host_board)
  target_include_directories(python_flow_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  add_test(NAME python_flow_test COMMAND python_flow_test)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_FOUND)
    add_test(NAME python_modules_test COMMAND ${Python3_EXECUTABLE} ${FXAI_ROOT}/tools/python_modules.py check)
  endif()
endif()
# v1.20.0: librerie via HTTPS con un server locale (OpenSSL sul PC al posto di mbedTLS)
if("FXAI_SERVICE_INTERP=1" IN_LIST FXAI_FEATURE_DEFINITIONS)
  find_package(OpenSSL QUIET)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  find_program(FXAI_OPENSSL_CLI openssl)
  if(OpenSSL_FOUND AND Python3_FOUND AND FXAI_OPENSSL_CLI)
    add_executable(https_fetch_host ${CMAKE_CURRENT_LIST_DIR}/https_fetch_host.cpp)
    target_link_libraries(https_fetch_host PRIVATE fxai_core OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
    target_include_directories(https_fetch_host PRIVATE ${CMAKE_CURRENT_LIST_DIR})
    add_test(NAME https_lib_test COMMAND bash ${CMAKE_CURRENT_LIST_DIR}/https_lib_test.sh $<TARGET_FILE:https_fetch_host> ${CMAKE_CURRENT_BINARY_DIR}/https_lib)
  endif()
endif()

foreach(t ${FXAI_TESTS})
  add_executable(${t} ${CMAKE_CURRENT_LIST_DIR}/${t}.cpp)
  target_link_libraries(${t} PRIVATE fxai_core fxai_host_board)
  target_include_directories(${t} PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  add_test(NAME ${t} COMMAND ${t})
endforeach()
# Tests that replace the global operator new with the pool router (src/mem_new.cpp),
# as the firmware does: every C++ allocation goes through the simulated pools.
# v1.17.0: apps_init_test (inizializzazione di tutte le modalita', entrambe le schede).
foreach(t mem_new_smoke oom_test apps_init_test)
  add_executable(${t} ${CMAKE_CURRENT_LIST_DIR}/${t}.cpp ${FXAI_DEVICE_SOURCES})
  target_link_libraries(${t} PRIVATE fxai_core fxai_host_board)
  target_include_directories(${t} PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  add_test(NAME ${t} COMMAND ${t})
endforeach()

# v1.24.0: il riferimento Python di Recursion e i valori attesi di recursion_test sono allineati.
if(TARGET recursion_test)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME recursion_reference_py COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/recursion_reference.py --check)
  endif()
endif()
# v1.26.0: il riferimento Python di Dyna Graph e i valori attesi di dyna_test sono allineati.
if(TARGET dyna_test)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME dyna_reference_py COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/dyna_reference.py --check)
  endif()
endif()
# v1.27.0: il riferimento Python di Conic Graphs e i valori attesi di conic_test sono allineati.
if(TARGET conic_test)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME conic_reference_py COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/conic_reference.py --check)
  endif()
endif()
# v1.28.0: il riferimento Python di Financial e i valori attesi di financial_test sono
# allineati (e, se installati, confrontati con numpy-financial e QuantLib).
if(TARGET financial_test)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME financial_reference_py COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/financial_reference.py --check)
  endif()
endif()
# v1.29.0: il riferimento Python di Spreadsheet (solo libreria standard) e i valori
# attesi di spreadsheet_test sono allineati.
if(TARGET spreadsheet_test)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME spreadsheet_reference_py COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/spreadsheet_reference.py --check)
  endif()
endif()
# v1.30.0: il riferimento Python di Picture Plot (solo libreria standard) e i valori
# attesi di picture_plot_test sono allineati.
if(TARGET picture_plot_test)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME picture_plot_reference_py COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/picture_plot_reference.py --check)
    # D-3: il convertitore delle fotografie per il PC (Pillow facoltativo).
    add_test(NAME pict_tool_py COMMAND ${Python3_EXECUTABLE} ${FXAI_ROOT}/tools/pict_tool.py --self-test)
  endif()
  target_compile_definitions(picture_plot_test PRIVATE FXAI_SOURCE_ROOT="${FXAI_ROOT}")
  target_compile_definitions(picture_plot_flow_test PRIVATE FXAI_SOURCE_ROOT="${FXAI_ROOT}")
endif()
if(TARGET system_manager_test)   # v1.31.0: controlla che ogni testo delle tre modalita' abbia la traduzione
  target_compile_definitions(system_manager_test PRIVATE FXAI_SOURCE_ROOT="${FXAI_ROOT}")
endif()
# The architecture test reads the sources it checks.
target_compile_definitions(architecture_test PRIVATE FXAI_SOURCE_ROOT="${FXAI_ROOT}")
if(TARGET conversion_v114_test)
  # conversion_v114_test genera e confronta docs/CONVERSION.md.
  target_compile_definitions(conversion_v114_test PRIVATE FXAI_SOURCE_ROOT="${FXAI_ROOT}")
endif()
# v1.15.0 (F1): sorgenti compilati per questa scheda, confrontati con il registro.
string(REPLACE ";" "," _fxai_compiled "${FXAI_COMPILED_SOURCES}")
target_compile_definitions(architecture_test PRIVATE FXAI_COMPILED_SOURCES="${_fxai_compiled}")

# ThreadSanitizer build of the allocator stress (two threads on the same pools).
# TSan cannot be combined with ASan: run_host_tests.sh --tsan uses its own build.
if(FXAI_TSAN AND FXAI_SANITIZE)
  message(FATAL_ERROR "FXAI_TSAN and FXAI_SANITIZE cannot be used in the same build directory")
endif()
if(FXAI_TSAN)
  add_executable(mem_pools_tsan ${CMAKE_CURRENT_LIST_DIR}/mem_pools_smoke.cpp ${FXAI_ROOT}/src/mem_pools.cpp ${FXAI_ROOT}/src/tlsf.cpp)
  target_include_directories(mem_pools_tsan PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${FXAI_INCLUDE_DIR})
  target_compile_definitions(mem_pools_tsan PRIVATE ${FXAI_BOARD_DEFINE})
  target_compile_options(mem_pools_tsan PRIVATE -fsanitize=thread -O1 -g)
  target_link_options(mem_pools_tsan PRIVATE -fsanitize=thread)
  target_link_libraries(mem_pools_tsan PRIVATE Threads::Threads)
  add_test(NAME mem_pools_tsan COMMAND mem_pools_tsan)
endif()

add_executable(picocalc_sim ${FXAI_ROOT}/src/platform/host/simulator.cpp)
target_link_libraries(picocalc_sim PRIVATE fxai_core fxai_host_board)
target_include_directories(picocalc_sim PRIVATE ${FXAI_ROOT}/src/platform/host)

# microSD image tool and the interoperability test with independent FAT/exFAT
# tools (dosfstools, exfatprogs, mtools); skipped when they are not installed.
add_executable(sd_image_tool ${FXAI_ROOT}/tools/sd_image_tool.cpp)
target_link_libraries(sd_image_tool PRIVATE fxai_core fxai_host_board)
target_include_directories(sd_image_tool PRIVATE ${FXAI_ROOT}/src/platform/host)
find_program(FXAI_MKFS_FAT mkfs.fat PATHS /usr/sbin /sbin)
find_program(FXAI_MCOPY mcopy)
if(FXAI_MKFS_FAT AND FXAI_MCOPY)
  add_test(NAME sd_interop_test COMMAND bash ${CMAKE_CURRENT_LIST_DIR}/sd_interop_test.sh $<TARGET_FILE:sd_image_tool> ${CMAKE_CURRENT_BINARY_DIR}/sd_interop)
endif()
