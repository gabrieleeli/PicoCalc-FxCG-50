# Portable sources shared by the RP2350 firmware and the host build (tests + simulator).
get_filename_component(FXAI_ROOT ${CMAKE_CURRENT_LIST_DIR}/.. ABSOLUTE)
set(FXAI_CORE_SOURCES
  ${FXAI_ROOT}/src/math_engine.cpp
  # Memory architecture (v1.9.0): pools, TLSF, PSRAM driver (host: stub),
  # board/memory-derived limits, runtime services (host: stubs), system report.
  ${FXAI_ROOT}/src/tlsf.cpp
  ${FXAI_ROOT}/src/mem_pools.cpp
  ${FXAI_ROOT}/src/limits.cpp
  ${FXAI_ROOT}/src/psram.cpp
  ${FXAI_ROOT}/src/system_runtime.cpp
  ${FXAI_ROOT}/src/system_info.cpp
  ${FXAI_ROOT}/src/bt_support.cpp
  ${FXAI_ROOT}/src/value.cpp
  ${FXAI_ROOT}/src/expression.cpp
  ${FXAI_ROOT}/src/calc_library.cpp
  ${FXAI_ROOT}/src/exact.cpp
  ${FXAI_ROOT}/src/memory.cpp
  ${FXAI_ROOT}/src/number_format.cpp
  ${FXAI_ROOT}/src/point_a.cpp
  ${FXAI_ROOT}/src/editors.cpp
  ${FXAI_ROOT}/src/graph.cpp
  ${FXAI_ROOT}/src/graph_model.cpp
  ${FXAI_ROOT}/src/graph_engine.cpp
  ${FXAI_ROOT}/src/graph_solve.cpp
  ${FXAI_ROOT}/src/graph3d_model.cpp
  ${FXAI_ROOT}/src/graph3d.cpp
  ${FXAI_ROOT}/src/table_model.cpp
  ${FXAI_ROOT}/src/diagnostics.cpp
  ${FXAI_ROOT}/src/file_store.cpp
  ${FXAI_ROOT}/src/graph_file.cpp
  ${FXAI_ROOT}/src/pict.cpp
  ${FXAI_ROOT}/src/sd_card.cpp
  ${FXAI_ROOT}/src/fatfs_store.cpp
  ${FXAI_ROOT}/third_party/fatfs/ff.c
  ${FXAI_ROOT}/third_party/fatfs/ffunicode.c
  ${FXAI_ROOT}/src/flash_fs.cpp
  ${FXAI_ROOT}/third_party/littlefs/lfs.c
  ${FXAI_ROOT}/third_party/littlefs/lfs_util.c
  ${FXAI_ROOT}/src/natural_editor.cpp
  ${FXAI_ROOT}/src/math_renderer.cpp
  ${FXAI_ROOT}/src/graphics_engine.cpp
  ${FXAI_ROOT}/src/font_renderer.cpp
  ${FXAI_ROOT}/src/font_data.cpp
  ${FXAI_ROOT}/src/animation_system.cpp
  ${FXAI_ROOT}/src/keyboard_input.cpp
  ${FXAI_ROOT}/src/ui_kit.cpp
  ${FXAI_ROOT}/src/line_editor.cpp
  ${FXAI_ROOT}/src/workspace.cpp
  ${FXAI_ROOT}/src/workspace_sections.cpp
  ${FXAI_ROOT}/src/storage.cpp
  ${FXAI_ROOT}/src/run_matrix.cpp
  ${FXAI_ROOT}/src/csv_io.cpp
  ${FXAI_ROOT}/src/graph_commands.cpp
  ${FXAI_ROOT}/src/solvers.cpp
  ${FXAI_ROOT}/src/equation.cpp
  ${FXAI_ROOT}/src/statistics.cpp
  ${FXAI_ROOT}/src/dist_math.cpp
  ${FXAI_ROOT}/src/app_registry.cpp
  ${FXAI_ROOT}/src/app_models.cpp
  ${FXAI_ROOT}/src/app_manager.cpp
  ${FXAI_ROOT}/src/firmware.cpp
  ${FXAI_ROOT}/src/apps/launcher.cpp
  ${FXAI_ROOT}/src/apps/symbols_app.cpp
  ${FXAI_ROOT}/src/apps/run_matrix_app.cpp
  ${FXAI_ROOT}/src/apps/matrix_editor.cpp
  ${FXAI_ROOT}/src/apps/answer_view.cpp
  ${FXAI_ROOT}/src/apps/widgets.cpp
  ${FXAI_ROOT}/src/apps/math_field.cpp
  ${FXAI_ROOT}/src/apps/equation_app.cpp
  ${FXAI_ROOT}/src/apps/statistics_app.cpp
  ${FXAI_ROOT}/src/apps/graph_app.cpp
  ${FXAI_ROOT}/src/apps/graph_plot.cpp
  ${FXAI_ROOT}/src/apps/graph_files.cpp
  ${FXAI_ROOT}/src/apps/graph_view.cpp
  ${FXAI_ROOT}/src/apps/table_app.cpp
  ${FXAI_ROOT}/src/apps/system_app.cpp
  ${FXAI_ROOT}/src/apps/memory_app.cpp
  ${FXAI_ROOT}/src/apps/conversion_app.cpp
  ${FXAI_ROOT}/src/apps/ai_chat_app.cpp
  ${FXAI_ROOT}/src/apps/graph3d_app.cpp
  ${FXAI_ROOT}/src/apps/graph3d_plot.cpp
  ${FXAI_ROOT}/src/ai_protocol.cpp
)
# ---------------------------------------------------------------------------
# v1.15.0 (F1): modalita' e servizi per scheda.
#
# La scheda viene da FXAI_BOARD (firmware, cmake/fxai_board.cmake) o da
# FXAI_TEST_BOARD (test host, fuzzing). Ogni modalita' e ogni servizio nuovi
# hanno un'opzione FXAI_MODE_<NOME> / FXAI_SERVICE_<NOME> con il valore
# predefinito della scheda; accenderli su una scheda non prevista e' un errore.
# Il codice riceve FXAI_MODE_<NOME>=0/1 e FXAI_SERVICE_<NOME>=0/1
# (FXAI_FEATURE_DEFINITIONS); il registro (src/app_registry.cpp) rende
# Available una modalita' solo quando la sua definizione e' 1, e
# tests/architecture_test.cpp confronta registro, definizioni e sorgenti
# compilati (FXAI_COMPILED_SOURCES). FXAI_EXCLUDED_OBJECTS e
# FXAI_EXCLUDED_SYMBOLS sono i nomi che non devono comparire nella mappa del
# linker (controllo in cmake/check_firmware_size.cmake).
if(DEFINED FXAI_BOARD)
  set(_fxai_feature_board "${FXAI_BOARD}")
elseif(DEFINED FXAI_TEST_BOARD)
  set(_fxai_feature_board "${FXAI_TEST_BOARD}")
else()
  set(_fxai_feature_board PICO_PLUS_2W)
endif()
set(FXAI_FEATURE_DEFINITIONS)
set(FXAI_FEATURE_SOURCES)
set(FXAI_EXCLUDED_OBJECTS)
set(FXAI_EXCLUDED_SYMBOLS)
set(FXAI_FEATURES_ON)
# fxai_feature(MODE|SERVICE <NOME> BOARDS <PICO_PLUS_2W PICO2W...> [SYMBOLS <nomi>] [SOURCES <file>...])
function(fxai_feature kind name)
  cmake_parse_arguments(F "" "" "BOARDS;SOURCES;SYMBOLS" ${ARGN})
  list(FIND F_BOARDS "${_fxai_feature_board}" _on_board)
  if(_on_board GREATER -1)
    set(_default ON)
  else()
    set(_default OFF)
  endif()
  set(_var "FXAI_${kind}_${name}")
  set(${_var} ${_default} CACHE BOOL "v1.15.0: ${kind} ${name} (schede: ${F_BOARDS})")
  if(${_var} AND _on_board EQUAL -1)
    message(FATAL_ERROR "${_var}=ON non e' previsto per ${_fxai_feature_board} (schede: ${F_BOARDS})")
  endif()
  set(_srcs)
  foreach(_s ${F_SOURCES})
    list(APPEND _srcs ${FXAI_ROOT}/${_s})
  endforeach()
  if(${_var})
    set(FXAI_FEATURE_DEFINITIONS ${FXAI_FEATURE_DEFINITIONS} ${_var}=1 PARENT_SCOPE)
    set(FXAI_FEATURE_SOURCES ${FXAI_FEATURE_SOURCES} ${_srcs} PARENT_SCOPE)
    set(FXAI_FEATURES_ON ${FXAI_FEATURES_ON} ${_var} PARENT_SCOPE)
  else()
    set(FXAI_FEATURE_DEFINITIONS ${FXAI_FEATURE_DEFINITIONS} ${_var}=0 PARENT_SCOPE)
    set(_objs ${FXAI_EXCLUDED_OBJECTS})
    foreach(_s ${F_SOURCES})
      list(APPEND _objs "${_s}.o")
    endforeach()
    set(FXAI_EXCLUDED_OBJECTS ${_objs} PARENT_SCOPE)
    set(FXAI_EXCLUDED_SYMBOLS ${FXAI_EXCLUDED_SYMBOLS} ${F_SYMBOLS} PARENT_SCOPE)
  endif()
endfunction()

# Servizi comuni (v1.15.0, M1). Sul Pico 2 W solo quelli che servono a
# eActivity e alle modalita' della v1.14.0.
fxai_feature(SERVICE TYPEDFILES BOARDS PICO_PLUS_2W PICO2W SOURCES src/typed_files.cpp)
fxai_feature(SERVICE MODESHELL  BOARDS PICO_PLUS_2W PICO2W SOURCES src/apps/mode_shell.cpp)
fxai_feature(SERVICE TEXTEDIT   BOARDS PICO_PLUS_2W PICO2W SOURCES src/text_editor.cpp)
fxai_feature(SERVICE STEPTASK   BOARDS PICO_PLUS_2W PICO2W SOURCES src/step_task.cpp)
fxai_feature(SERVICE GRAPH2D    BOARDS PICO_PLUS_2W SYMBOLS 6graph2d SOURCES src/graph2d.cpp)
fxai_feature(SERVICE BINDING    BOARDS PICO_PLUS_2W SYMBOLS BindingResolver DependencyGraph SOURCES src/binding.cpp)
# v1.20.0: nucleo nuovo e condiviso (lexer e preprocessore, parser C/C++ e C#,
# analisi, macchina, heap con GC, librerie native, caricatore dei progetti).
fxai_feature(SERVICE INTERP     BOARDS PICO_PLUS_2W SYMBOLS 4prog
  SOURCES src/coroutine.cpp src/program_lex.cpp src/program_parse.cpp src/program_parse_cs.cpp src/program_parse_java.cpp
          src/program_compile.cpp src/program_compile_decl.cpp src/program_compile_stmt.cpp src/program_compile_expr.cpp
          src/program_compile_call.cpp src/program_natives.cpp src/program_vm.cpp src/program_heap.cpp src/program_format.cpp
          src/program_lib.cpp src/program_lib_c.cpp src/program_lib_cpp.cpp src/program_lib_cs.cpp src/program_fx.cpp
          src/program_compile_java.cpp src/program_lib_java.cpp src/program_lib_java_util.cpp src/program_regex.cpp src/program_fdlibm.cpp
          src/program_project.cpp src/sha256.cpp src/json_lite.cpp src/lib_manager.cpp src/lib_fetch.cpp src/code_store.cpp)
# Modalita' non ancora realizzate (nessun sorgente fino alla loro milestone):
# l'opzione esiste gia' perche' il registro dichiara su quali schede possono esistere.
fxai_feature(MODE EACTIVITY    BOARDS PICO_PLUS_2W PICO2W SYMBOLS EActivityApp SOURCES src/eactivity.cpp src/apps/eactivity_app.cpp)
# v1.17.0: modalita' Base, solo sulla Pimoroni Pico Plus 2 W (controller + nucleo proprio).
# v1.29.0: Spreadsheet alla parita' del capitolo 9 (nucleo puro in quattro file: celle e ricalcolo,
# modifiche, condizioni e intervalli dei grafici, file e CSV).
fxai_feature(MODE SPREADSHEET  BOARDS PICO_PLUS_2W SYMBOLS SpreadsheetApp 2fx5sheet
  SOURCES src/spreadsheet.cpp src/spreadsheet_edit.cpp src/spreadsheet_format.cpp src/spreadsheet_file.cpp
          src/apps/spreadsheet_app.cpp src/apps/spreadsheet_forms.cpp src/apps/spreadsheet_view.cpp)
# v1.36.0: le altre modalita' si possono escludere una per volta (tools/test_modes_off.sh); questa no.
if(_fxai_feature_board STREQUAL "PICO_PLUS_2W" AND NOT FXAI_MODE_SPREADSHEET)
  message(FATAL_ERROR "FXAI_MODE_SPREADSHEET=OFF non e' previsto: Memory e Link salvano il foglio, Statistics e Picture Plot usano i suoi dati (StatSource, colori delle liste)")
endif()
fxai_feature(MODE DYNAGRAPH    BOARDS PICO_PLUS_2W SYMBOLS DynaGraphApp SOURCES src/dyna.cpp src/apps/dyna_app.cpp)
fxai_feature(MODE RECURSION    BOARDS PICO_PLUS_2W SYMBOLS RecursionApp SOURCES src/recursion.cpp src/apps/recursion_app.cpp)
fxai_feature(MODE CONICGRAPHS  BOARDS PICO_PLUS_2W SYMBOLS ConicGraphsApp SOURCES src/conic.cpp src/apps/conic_app.cpp)
# v1.25.0: matematica delle coniche comune a Conic Graphs e Geometry (forma generale ruotata,
# elementi, tangenti, intersezioni, riconoscimento dei luoghi), solo Pimoroni Pico Plus 2 W.
fxai_feature(SERVICE CONICMATH  BOARDS PICO_PLUS_2W SYMBOLS 2fx9conicmath SOURCES src/conic_math.cpp)
fxai_feature(MODE PROGRAM      BOARDS PICO_PLUS_2W SYMBOLS ProgramApp SOURCES src/program_mode.cpp src/apps/program_app.cpp)
fxai_feature(MODE FINANCIAL    BOARDS PICO_PLUS_2W SYMBOLS FinancialApp SOURCES src/financial.cpp src/apps/financial_app.cpp)
# v1.31.0: Link v2 e controller alla parita' del capitolo 13 (link_session.cpp, link_app.cpp).
fxai_feature(MODE LINK         BOARDS PICO_PLUS_2W SYMBOLS LinkApp SOURCES src/apps/link_app.cpp)
# v1.31.0: Memory e System alla parita' dei capitoli 11 e 12, disco USB con @MainMem,
# Examination e risparmio energetico, solo sulla Pimoroni Pico Plus 2 W; sul Pico 2 W
# congelato restano memory_app.cpp e system_app.cpp della v1.16.0.
fxai_feature(SERVICE MEMSYS    BOARDS PICO_PLUS_2W SYMBOLS 2fx7mainmem 2fx4smem 2fx4exam 2fx5power 2fx3sys 2fx7usbdisk
  SOURCES src/main_memory.cpp src/storage_browser.cpp src/power_policy.cpp src/system_state.cpp src/system_manager.cpp
          src/link_protocol.cpp src/link_session.cpp   # v1.36.0: le usano anche i servizi sopra le modalita' (plus_services.cpp)
          src/usb_disk.cpp src/exam_mode.cpp src/ui_language.cpp src/apps/plus_services.cpp src/apps/memory_browser.cpp src/apps/memory_plus_app.cpp src/apps/system_plus_app.cpp)
# v1.19.0: Geometry alla parita' del capitolo 14 (nucleo puro in cinque file, controller e disegno).
# v1.25.0: geometria analitica del piano (nucleo di calcolo puro geometry_analytic.cpp, Formule).
fxai_feature(MODE GEOMETRY     BOARDS PICO_PLUS_2W SYMBOLS GeometryApp 2fx3geo
  SOURCES src/geometry.cpp src/geometry_build.cpp src/geometry_measure.cpp src/geometry_anim.cpp src/geometry_file.cpp
          src/geometry_analytic.cpp src/geometry_formula.cpp src/geometry_conic.cpp
          src/apps/geometry_app.cpp src/apps/geometry_view.cpp)
fxai_feature(MODE PICTUREPLOT  BOARDS PICO_PLUS_2W SYMBOLS PicturePlotApp SOURCES src/picture_plot.cpp src/picture_plot_file.cpp src/apps/picture_plot_app.cpp src/apps/picture_plot_list.cpp src/apps/picture_plot_axtrans.cpp)
# v1.18.0: Statistics alla parita' del capitolo 6 (nucleo, distribuzioni condivise,
# controller) e Distribution come modalita' Base, solo sulla Pimoroni Pico Plus 2 W;
# sul Pico 2 W congelato Statistics resta il codice della v1.16.0 (statistics_app.cpp).
fxai_feature(SERVICE STATFULL  BOARDS PICO_PLUS_2W SYMBOLS FitTask AnovaTask StatPlusView
  SOURCES src/stat_engine.cpp src/dist_core.cpp src/apps/statistics_plus_app.cpp src/apps/stat_plot.cpp)
# v1.32.0: Distribution alla parita' del capitolo 18 (controller in tre sorgenti) e il componente
# comune di sfondo, PICTURE, Fade I/O e BGV-WIN (graph_pictures.cpp).
fxai_feature(MODE DISTRIBUTION BOARDS PICO_PLUS_2W SYMBOLS DistributionApp GraphPictures
  SOURCES src/distribution.cpp src/apps/distribution_app.cpp src/apps/distribution_functions.cpp src/apps/distribution_view.cpp src/apps/graph_pictures.cpp)
# v1.22.1: CONVERSION completo (dal branch della v1.14.0 mai unito): l'unica tabella
# delle unita' (units.cpp, letta anche da OPTN › CONVERT e da valore[da]▶[a] di
# Run-Matrix), le conversioni di formato e il controller nuovo, solo sulla
# Pimoroni Pico Plus 2 W; sul Pico 2 W congelato restano la tabella e la
# modalita' della v1.16.0 (calc_library.cpp, conversion_app.cpp).
fxai_feature(SERVICE UNITS     BOARDS PICO_PLUS_2W SYMBOLS 2fx5units 2fx7unitfmt
  SOURCES src/units.cpp src/unit_formats.cpp src/apps/conversion_plus_app.cpp)
# v1.22.1: catalogo delle costanti (dal branch della v1.14.0 mai unito): l'unica
# tabella physical_constants.cpp (CODATA 2022, SI 2019, IAU) letta dal parser,
# dall'editor e dalla cronologia (glifi), da OPTN › CONST di Run-Matrix (due
# livelli), dalle pagine COSTANTI di SYMBOLS e dalle unita' atomiche di units.cpp;
# solo sulla Plus (il Pico 2 W congelato tiene le 22 costanti della v1.16.0).
fxai_feature(SERVICE PHYSCONST BOARDS PICO_PLUS_2W SYMBOLS 2fx9physconst SOURCES src/physical_constants.cpp)
# v1.22.1: Graph e Table alla parita' completa (dal branch della v1.18.0 mai unito):
# Dual Screen G+G, Graph to Table e T+G, FORMAT durante lo SKETCH, suffissi ° ʳ ᵍ,
# immagini a due livelli e cartelle, correzioni E1-E6, solo sulla Plus. Il disegno
# condiviso dei riquadri (src/apps/graph_view.cpp, codice spostato da graph_plot e
# table_app) e' compilato su entrambe le schede; sul Pico 2 W congelato tutte le
# funzioni nuove restano spente (features::kGraphParity) e si comporta come la v1.16.0.
fxai_feature(SERVICE GRAPHPARITY BOARDS PICO_PLUS_2W SYMBOLS 8GraphApp9storeGtoT 8GraphApp12tableKeyGtoT SOURCES src/apps/graph_dual.cpp)
# v1.23.0: sulla Pimoroni Pico Plus 2 W tutti i file dell'utente sono sulla microSD.
# v1.24.0: la migrazione della flash interna (servizio FLASHMIG della v1.23.0) non c'e'
# piu'; resta un controllo in sola lettura della flash delle versioni <= v1.22.1 per chi
# salta la v1.23.0 (superblocco del LittleFS a 0x401000, record della v1.8.0 a 0x3E0000:
# avvisa e non scrive nulla) e la vista eActivity [FLASHOLD] della cartella dei conflitti
# che la v1.23.0 ha lasciato sulla microSD. Solo sulla Plus.
fxai_feature(SERVICE OLDFLASH  BOARDS PICO_PLUS_2W SYMBOLS 2fx8oldflash
  SOURCES src/old_flash.cpp src/rooted_fs.cpp)
# Python: MicroPython v1.24.1 (porta embed, third_party/micropython) compilato in C
# senza warning ne' sanitizer (codice di terzi, come FatFs e LittleFS).
file(GLOB _fxai_mp_py RELATIVE ${FXAI_ROOT} ${FXAI_ROOT}/third_party/micropython/micropython_embed/py/*.c)
list(SORT _fxai_mp_py)
set(FXAI_MICROPYTHON_C ${_fxai_mp_py}
  third_party/micropython/micropython_embed/shared/runtime/gchelper_generic.c
  third_party/micropython/usermod/picocalc/modcasioplot.c third_party/micropython/usermod/picocalc/modrandom.c third_party/micropython/usermod/picocalc/modcas.c
  third_party/micropython/usermod/picocalc/pcevex.c
  third_party/micropython/usermod/picocalc/pyglue.c)
fxai_feature(MODE PYTHON       BOARDS PICO_PLUS_2W SYMBOLS PythonApp pc_py_glue SOURCES src/python_port.cpp src/python_modules.cpp src/python_files.cpp src/apps/python_app.cpp ${FXAI_MICROPYTHON_C})
if(FXAI_MODE_PYTHON)
  set(_fxai_mp_abs)
  foreach(_s ${FXAI_MICROPYTHON_C})
    list(APPEND _fxai_mp_abs ${FXAI_ROOT}/${_s})
  endforeach()
  set(_fxai_mp_defs)
  if(NOT CMAKE_CROSSCOMPILING)
    set(_fxai_mp_defs MICROPY_NLR_SETJMP=1)   # PC: setjmp/longjmp (seguiti dai sanitizer)
  endif()
  set_source_files_properties(${_fxai_mp_abs} PROPERTIES
    COMPILE_OPTIONS "-w;-fno-sanitize=all;-std=gnu99"
    COMPILE_DEFINITIONS "${_fxai_mp_defs}"
    INCLUDE_DIRECTORIES "${FXAI_ROOT}/third_party/micropython;${FXAI_ROOT}/third_party/micropython/micropython_embed")
endif()
# v1.33.0: modalita' CAS con il motore Giac modificato (third_party/giac, GPL3; libtommath,
# Unlicense), solo sulla Pimoroni Pico Plus 2 W. Giac e src/cas_port.cpp, l'unico sorgente che
# lo include, si collegano in un oggetto a parte (cmake/fxai_giac.cmake).
fxai_feature(MODE CAS BOARDS PICO_PLUS_2W SYMBOLS CasApp 2fx3cas fxcas_malloc
  SOURCES src/cas_memory.cpp src/cas_state.cpp src/cas.cpp src/cas_convert.cpp src/cas_solve.cpp src/cas_calculus.cpp src/cas_help.cpp src/cas_linear.cpp src/cas_link.cpp src/cas_matrix.cpp src/cas_more.cpp src/cas_multi.cpp src/cas_ode.cpp src/cas_param.cpp src/cas_polysystem.cpp src/cas_series.cpp src/cas_transform.cpp src/cas_study.cpp src/cas_study_param.cpp src/cas_steps.cpp src/cas_steps_factor.cpp src/cas_steps_integral.cpp src/cas_steps_linear.cpp src/cas_steps_matrix.cpp src/cas_steps_more.cpp src/cas_steps_solve.cpp src/cas_steps_system.cpp src/cas_verify.cpp src/cas_waves.cpp src/cas_bench.cpp
          src/apps/cas_app.cpp src/apps/cas_view.cpp src/apps/cas_detail.cpp)
if(FXAI_MODE_CAS)
  include(${FXAI_ROOT}/cmake/fxai_giac.cmake)
  fxai_giac_object(FXAI_GIAC_OBJECT)
endif()
list(APPEND FXAI_CORE_SOURCES ${FXAI_FEATURE_SOURCES})
# v1.24.0: nel firmware della Pimoroni Pico Plus 2 W LittleFS non c'e' piu' (ne' il file
# system che formatta, flash_fs.cpp, ne' il lettore in sola lettura della v1.23.0): la
# mappa del linker non deve contenere lfs_*, LittleFsFileSystem ne' i simboli della
# migrazione. I test sull'host della Plus tengono LittleFS completo: servono a scrivere
# le flash della v1.22.1 che il controllo in sola lettura riconosce (old_flash_test).
if(DEFINED FXAI_BOARD AND FXAI_BOARD STREQUAL "PICO_PLUS_2W")
  list(REMOVE_ITEM FXAI_CORE_SOURCES ${FXAI_ROOT}/src/flash_fs.cpp ${FXAI_ROOT}/third_party/littlefs/lfs.c
       ${FXAI_ROOT}/third_party/littlefs/lfs_util.c)
  list(APPEND FXAI_EXCLUDED_OBJECTS lfs.c.o lfs_util.c.o flash_fs.cpp.o legacy_fs.cpp.o flash_migration.cpp.o flash_migration_view.cpp.o)
  list(APPEND FXAI_EXCLUDED_SYMBOLS lfs_ LittleFsFileSystem LegacyFs 2fx4fmig)
endif()
# v1.16.0: sorgenti ottimizzati per dimensione sul Raspberry Pi Pico 2 W
# (CMakeLists.txt): eActivity e le parti che non stanno sui percorsi di calcolo
# e di disegno (record del workspace, file, impostazioni, relay AI). Il
# comportamento non cambia; il calcolo e i grafici restano a FXAI_OPT_LEVEL.
set(FXAI_PICO2W_SIZE_SOURCES
  ${FXAI_ROOT}/src/apps/eactivity_app.cpp ${FXAI_ROOT}/src/eactivity.cpp ${FXAI_ROOT}/src/text_editor.cpp
  ${FXAI_ROOT}/src/workspace.cpp ${FXAI_ROOT}/src/workspace_sections.cpp ${FXAI_ROOT}/src/graph_file.cpp
  ${FXAI_ROOT}/src/apps/graph_files.cpp ${FXAI_ROOT}/src/csv_io.cpp ${FXAI_ROOT}/src/typed_files.cpp
  ${FXAI_ROOT}/src/apps/system_app.cpp ${FXAI_ROOT}/src/apps/memory_app.cpp ${FXAI_ROOT}/src/apps/ai_chat_app.cpp
  ${FXAI_ROOT}/src/ai_protocol.cpp ${FXAI_ROOT}/src/apps/mode_shell.cpp)
# v1.20.0: sulla Pimoroni Pico Plus 2 W il codice di Program che non e' il ciclo
# della macchina (lexer, parser, compilatore, librerie native, formati,
# archivio, gestore delle librerie, controller) e' ottimizzato per dimensione:
# si esegue una volta per RUN o per tasto. program_vm.cpp (ciclo delle
# istruzioni), program_heap.cpp (allocazione e GC) e coroutine.cpp restano a
# -O2. Senza questa lista l'immagine supera il budget del 90 % della partizione.
set(FXAI_PLUS_SIZE_SOURCES
  ${FXAI_ROOT}/src/program_lex.cpp ${FXAI_ROOT}/src/program_parse.cpp ${FXAI_ROOT}/src/program_parse_cs.cpp
  ${FXAI_ROOT}/src/program_parse_java.cpp ${FXAI_ROOT}/src/program_compile.cpp ${FXAI_ROOT}/src/program_compile_decl.cpp
  ${FXAI_ROOT}/src/program_compile_stmt.cpp ${FXAI_ROOT}/src/program_compile_expr.cpp ${FXAI_ROOT}/src/program_compile_call.cpp
  ${FXAI_ROOT}/src/program_natives.cpp ${FXAI_ROOT}/src/program_format.cpp ${FXAI_ROOT}/src/program_lib.cpp
  ${FXAI_ROOT}/src/program_lib_c.cpp ${FXAI_ROOT}/src/program_lib_cpp.cpp ${FXAI_ROOT}/src/program_lib_cs.cpp
  ${FXAI_ROOT}/src/program_fx.cpp ${FXAI_ROOT}/src/program_project.cpp ${FXAI_ROOT}/src/json_lite.cpp
  ${FXAI_ROOT}/src/program_compile_java.cpp ${FXAI_ROOT}/src/program_lib_java.cpp ${FXAI_ROOT}/src/program_lib_java_util.cpp
  ${FXAI_ROOT}/src/program_regex.cpp ${FXAI_ROOT}/src/program_fdlibm.cpp
  ${FXAI_ROOT}/src/lib_manager.cpp ${FXAI_ROOT}/src/lib_fetch.cpp ${FXAI_ROOT}/src/code_store.cpp
  ${FXAI_ROOT}/src/program_mode.cpp ${FXAI_ROOT}/src/apps/program_app.cpp)
# v1.21.0: sulla Plus anche i controller d'interfaccia di Statistics, Geometry e Table
# (menu, elenchi, moduli: un tasto alla volta) sono ottimizzati per dimensione, come
# previsto in ANALISI_FONTI_v1.21.0.md §7; i motori di calcolo (stat_engine, geometry_*,
# table), il disegno (graph_plot, geometry_view, stat_plot) e il ciclo dell'interprete
# restano a FXAI_OPT_LEVEL.
set(FXAI_PLUS_UI_SIZE_SOURCES
  ${FXAI_ROOT}/src/apps/statistics_plus_app.cpp ${FXAI_ROOT}/src/apps/geometry_app.cpp ${FXAI_ROOT}/src/apps/table_app.cpp
  # v1.22.0: gli altri controller d'interfaccia (un tasto alla volta) e i formati dei file di Geometry;
  # i percorsi di calcolo e di disegno (motore, grafici, 3D, foglio, VM di Program e di Python) restano a -O2
  ${FXAI_ROOT}/src/apps/run_matrix_app.cpp ${FXAI_ROOT}/src/apps/graph_app.cpp ${FXAI_ROOT}/src/apps/graph3d_app.cpp
  ${FXAI_ROOT}/src/apps/equation_app.cpp ${FXAI_ROOT}/src/apps/matrix_editor.cpp ${FXAI_ROOT}/src/apps/link_app.cpp
  ${FXAI_ROOT}/src/apps/financial_app.cpp ${FXAI_ROOT}/src/apps/picture_plot_app.cpp ${FXAI_ROOT}/src/apps/distribution_app.cpp
  ${FXAI_ROOT}/src/apps/distribution_functions.cpp ${FXAI_ROOT}/src/apps/graph_pictures.cpp
  ${FXAI_ROOT}/src/apps/cas_app.cpp ${FXAI_ROOT}/src/apps/cas_view.cpp ${FXAI_ROOT}/src/apps/cas_detail.cpp
  ${FXAI_ROOT}/src/apps/dyna_app.cpp ${FXAI_ROOT}/src/apps/recursion_app.cpp ${FXAI_ROOT}/src/apps/spreadsheet_app.cpp
  ${FXAI_ROOT}/src/apps/spreadsheet_forms.cpp ${FXAI_ROOT}/src/apps/spreadsheet_view.cpp
  # v1.30.0: lista dei file, Plot List e moduli di Picture Plot (AXTRANS, che disegna, resta a -O2)
  ${FXAI_ROOT}/src/apps/picture_plot_list.cpp
  ${FXAI_ROOT}/src/apps/conic_app.cpp ${FXAI_ROOT}/src/apps/symbols_app.cpp ${FXAI_ROOT}/src/geometry_file.cpp
  # v1.25.0: i testi della schermata Formule di Geometry (costruiti a ogni F6, non nel disegno)
  ${FXAI_ROOT}/src/geometry_formula.cpp
  # v1.22.1: tabelle e convertitori di CONVERSION e il suo controller (un tasto alla volta)
  ${FXAI_ROOT}/src/units.cpp ${FXAI_ROOT}/src/unit_formats.cpp ${FXAI_ROOT}/src/apps/conversion_plus_app.cpp
  ${FXAI_ROOT}/src/physical_constants.cpp
  # v1.22.1: regole del Dual Screen di Graph e Table (logica, non il disegno delle curve)
  ${FXAI_ROOT}/src/apps/graph_dual.cpp)
# v1.22.1: sulla Plus anche il codice freddo fuori dai motori di calcolo e di disegno
# (un tasto, un salvataggio o un trasferimento alla volta): editor naturale,
# cronologia e ricalcolo di Run-Matrix (il valutatore resta a -O2), diagnostica,
# avvio e autosalvataggio, protocollo di Link, archivio dei file, HTTPS, widget.
# Recupera circa 84 KB per CONVERSION, costanti e Graph/Table senza alzare il
# budget del 90 % (docs/reports/SVILUPPO_v1.22.1.md).
set(FXAI_PLUS_COLD_SIZE_SOURCES
  ${FXAI_ROOT}/src/natural_editor.cpp ${FXAI_ROOT}/src/run_matrix.cpp ${FXAI_ROOT}/src/diagnostics.cpp
  ${FXAI_ROOT}/src/firmware.cpp ${FXAI_ROOT}/src/link_protocol.cpp ${FXAI_ROOT}/src/file_store.cpp
  ${FXAI_ROOT}/src/platform/pico/fetch_pico.cpp ${FXAI_ROOT}/src/apps/widgets.cpp
  # dopo Graph/Table (blocco c): esecuzione dei comandi grafici (un EXE alla volta) e il
  # controller di Python, la "prima riserva" della v1.22.0; la riduzione della tela,
  # il suo ciclo caldo, e' passata nel nucleo (py::drawReduced in python_port.cpp, -O2)
  ${FXAI_ROOT}/src/graph_commands.cpp ${FXAI_ROOT}/src/apps/python_app.cpp
  # v1.24.0: controllo della flash vecchia (una volta per avvio) e vista [FLASHOLD]
  ${FXAI_ROOT}/src/old_flash.cpp ${FXAI_ROOT}/src/rooted_fs.cpp)
# Sorgenti compilati (relativi al repository), per architecture_test.
set(FXAI_COMPILED_SOURCES)
foreach(_s ${FXAI_CORE_SOURCES})
  file(RELATIVE_PATH _rel ${FXAI_ROOT} ${_s})
  list(APPEND FXAI_COMPILED_SOURCES ${_rel})
endforeach()
if(FXAI_MODE_CAS)
  list(APPEND FXAI_COMPILED_SOURCES src/cas_port.cpp)
  list(APPEND FXAI_CORE_SOURCES ${FXAI_GIAC_OBJECT})
endif()

# Device-only sources: the global operator new that routes every C++
# allocation through the memory pools (host tests link it explicitly where
# they exercise it, see tests/CMakeLists.txt).
set(FXAI_DEVICE_SOURCES
  ${FXAI_ROOT}/src/mem_new.cpp
)
set(FXAI_INCLUDE_DIR ${FXAI_ROOT}/include ${FXAI_ROOT}/third_party/fatfs ${FXAI_ROOT}/third_party/littlefs)
# FatFs (1-clause BSD) and LittleFS (BSD-3-Clause) are vendored unmodified: their own warnings are not ours.
set_source_files_properties(${FXAI_ROOT}/third_party/fatfs/ff.c ${FXAI_ROOT}/third_party/fatfs/ffunicode.c
  ${FXAI_ROOT}/third_party/littlefs/lfs.c ${FXAI_ROOT}/third_party/littlefs/lfs_util.c PROPERTIES COMPILE_OPTIONS "-w")
file(READ ${FXAI_ROOT}/VERSION FXAI_VERSION_RAW)
string(STRIP "${FXAI_VERSION_RAW}" FXAI_VERSION_STRING)
