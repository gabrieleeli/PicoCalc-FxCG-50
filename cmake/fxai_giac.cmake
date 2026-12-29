# Giac, libtommath e src/cas_port.cpp uniti in un solo oggetto (v1.33.0, solo Pimoroni Pico
# Plus 2 W; stessa ricetta sul PC e sul Cortex-M33).
#
#   sorgenti --(opzioni della porta Numworks, senza RTTI, -w)--> .o
#   ld -r con cmake/fxai_giac.ld   .data, .bss e .init_array diventano fxcas_data, fxcas_bss,
#                                  fxcas_init: i costruttori partono solo aprendo la modalita'
#   objcopy                        new, malloc... diventano fxcas_* (src/cas_memory.cpp), tutti
#                                  i simboli tranne l'interfaccia diventano locali
#
# fxai_giac_object(<variabile>): percorso dell'oggetto, da aggiungere ai sorgenti.
set(FXAI_GIAC_DIR ${FXAI_ROOT}/third_party/giac)
set(FXAI_TOMMATH_DIR ${FXAI_ROOT}/third_party/libtommath)
function(fxai_giac_object out)
  file(GLOB _giac ${FXAI_GIAC_DIR}/src/*.cc)
  file(GLOB _tom ${FXAI_TOMMATH_DIR}/*.c)
  list(SORT _giac)
  list(SORT _tom)
  set(_defs DEVICE NUMWORKS NSPIRE_NEWLIB HAVE_CONFIG_H IN_GIAC TIMEOUT NO_STDEXCEPT GIAC_BINARY_ARCHIVE NO_RTTI
      NO_UNARY_FUNCTION_COMPOSE NO_TEMPLATE_MULTGCD GIAC_NO_OPTIMIZATIONS STATIC_BUILTIN_LEXER_FUNCTIONS)
  set(_opt -Os)
  if(NOT CMAKE_CROSSCOMPILING)
    set(_opt -O1 -g0)               # PC: compilazione breve
    # niente sanitizer ne' copertura del fuzzer nel codice di terzi (come MicroPython)
    list(APPEND _opt -fno-sanitize=all -fno-stack-protector -U_FORTIFY_SOURCE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
      list(APPEND _opt -fno-sanitize-coverage=edge,inline-8bit-counters,pc-table,trace-cmp,indirect-calls)
    endif()
  endif()
  set(_cxx -std=gnu++17 -fno-rtti -fexceptions -fno-math-errno -fno-threadsafe-statics -fdata-sections -ffunction-sections
      -fno-strict-aliasing -fpermissive -fno-common "SHELL:-include ${FXAI_GIAC_DIR}/compat/fxai_giac.h")
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    list(APPEND _cxx -fno-gnu-unique)
  else()
    # solo i fuzzer si compilano con clang: con i controlli degli indici di libstdc++
    list(APPEND _cxx -Wno-c++11-narrowing -D_GLIBCXX_ASSERTIONS)
  endif()
  add_library(fxai_giac OBJECT ${_giac})
  target_compile_options(fxai_giac PRIVATE ${_opt} ${_cxx} -w)
  # la porta e' codice nostro: con gli avvisi
  add_library(fxai_giac_port OBJECT ${FXAI_ROOT}/src/cas_port.cpp)
  target_compile_options(fxai_giac_port PRIVATE ${_opt} ${_cxx} -Wall -Wextra -Wno-psabi)
  add_library(fxai_tommath OBJECT ${_tom})
  # In C malloc e' nota al compilatore come funzione che non lancia: sull'ARM chi la chiama diventa
  # «cantunwind» e un'eccezione (AC, memoria finita) ci si ferma. Con questi nomi no.
  target_compile_definitions(fxai_tommath PRIVATE MP_MALLOC=fxcas_malloc MP_REALLOC=fxcas_mp_realloc MP_CALLOC=fxcas_calloc MP_FREE=fxcas_mp_free)
  target_compile_options(fxai_tommath PRIVATE ${_opt} -fexceptions -ffunction-sections -fdata-sections -fno-common -w)
  foreach(_t fxai_giac fxai_giac_port)
    target_include_directories(${_t} PRIVATE ${FXAI_ROOT}/include)
    target_include_directories(${_t} SYSTEM PRIVATE ${FXAI_GIAC_DIR}/compat ${FXAI_GIAC_DIR}/src)
    target_compile_definitions(${_t} PRIVATE ${_defs})
  endforeach()
  foreach(_t fxai_giac fxai_giac_port fxai_tommath)
    target_include_directories(${_t} SYSTEM PRIVATE ${FXAI_TOMMATH_DIR})
    set_target_properties(${_t} PROPERTIES POSITION_INDEPENDENT_CODE $<NOT:$<BOOL:${CMAKE_CROSSCOMPILING}>>)
  endforeach()
  set(_dir ${CMAKE_CURRENT_BINARY_DIR}/giac)
  file(MAKE_DIRECTORY ${_dir})
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)      # nomi del compilatore: size_t e funzioni del runtime
    set(_z m)
  else()
    set(_z j)
  endif()
  if(CMAKE_CROSSCOMPILING)
    set(_atexit __aeabi_atexit)
    set(_assert __assert_func)
  else()
    set(_atexit __cxa_atexit)
    set(_assert __assert_fail)
  endif()
  configure_file(${FXAI_ROOT}/cmake/fxai_giac.syms.in ${_dir}/fxai_giac.syms @ONLY)
  set(_all ${_dir}/giac_all.o)
  set(_final ${_dir}/fxai_giac_engine.o)
  set(_list ${_dir}/objects.rsp)
  file(GENERATE OUTPUT ${_list} CONTENT
    "$<JOIN:$<TARGET_OBJECTS:fxai_giac_port>,\n>\n$<JOIN:$<TARGET_OBJECTS:fxai_giac>,\n>\n$<JOIN:$<TARGET_OBJECTS:fxai_tommath>,\n>\n")
  # Con clang (i fuzzer) CMake sceglie lld e llvm-objcopy, che non hanno queste opzioni.
  set(_ld ${CMAKE_LINKER})
  set(_objcopy ${CMAKE_OBJCOPY})
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    find_program(FXAI_GNU_LD NAMES ld.bfd ld REQUIRED)
    find_program(FXAI_GNU_OBJCOPY NAMES objcopy REQUIRED)
    set(_ld ${FXAI_GNU_LD})
    set(_objcopy ${FXAI_GNU_OBJCOPY})
  endif()
  add_custom_command(OUTPUT ${_final}
    COMMAND ${_ld} -r --force-group-allocation -T ${FXAI_ROOT}/cmake/fxai_giac.ld -o ${_all} @${_list}
    COMMAND ${_objcopy} --redefine-syms=${_dir}/fxai_giac.syms
            --wildcard --keep-global-symbol=_ZN2fx3cas4port6detail10engineOpenEv --keep-global-symbol=_ZN2fx3cas4port6detail11engineCloseEv
            --keep-global-symbol=_ZN2fx3cas4port6detail10engineEval* ${_all} ${_final}
    COMMAND ${CMAKE_COMMAND} -E rm -f ${_all}
    DEPENDS fxai_giac fxai_giac_port fxai_tommath $<TARGET_OBJECTS:fxai_giac> $<TARGET_OBJECTS:fxai_giac_port> $<TARGET_OBJECTS:fxai_tommath>
            ${FXAI_ROOT}/cmake/fxai_giac.ld ${_dir}/fxai_giac.syms
    COMMENT "Giac: un solo oggetto con la sua memoria" VERBATIM)
  set_source_files_properties(${_final} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
  set(${out} ${_final} PARENT_SCOPE)
endfunction()
