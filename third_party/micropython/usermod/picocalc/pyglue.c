/* Colla in C tra MicroPython (porta embed) e src/python_port.cpp
 * (v1.17.0, PicoCalc FxCG-50). Scritta per questo progetto. Sostituisce
 * port/embed_util.c e port/mphalport.c del pacchetto embed: l'interprete gira
 * su una pila propria preparata da python_port.cpp. */
#include <string.h>
#include "py/compile.h"
#include "py/gc.h"
#include "py/mphal.h"
#include "py/repl.h"
#include "py/runtime.h"
#include "py/stackctrl.h"
#include "shared/runtime/gchelper.h"
#include "py/builtin.h"
#include "py/lexer.h"
#include "py/mperrno.h"

void pc_py_write(const char *s, size_t n);
void pc_py_fatal(void);
void pc_py_error_output(int on);                       /* v1.22.0: righe d'errore marcate */
void pc_py_error_frame(const char *file, int line);    /* cornici dell'errore, dalla piu' interna */
void pc_py_check_source(qstr source_name, const char *src, size_t len);   /* v1.22.0: UTF-8 (pcevex.c) */

mp_uint_t pc_py_stdout_tx_strn(const char *str, size_t len) { pc_py_write(str, len); return len; }
void mp_hal_stdout_tx_strn_cooked(const char *str, size_t len) { pc_py_write(str, len); }
int pc_py_stdin_rx_chr(void) { return '\n'; }

void pc_py_glue_init(void *heap, size_t heap_size, void *stack_top, size_t stack_limit) {
    mp_stack_set_top(stack_top);
    mp_stack_set_limit(stack_limit);
    gc_init(heap, (uint8_t *)heap + heap_size);
    mp_init();
}
void pc_py_glue_deinit(void) {
    gc_sweep_all();
    mp_deinit();
}
/* v1.22.0: sys.path del lavoro seguente (stringhe UTF-8). */
void pc_py_glue_set_path(size_t n, const char *const *paths) {
    nlr_buf_t nlr;
    if (nlr_push(&nlr) == 0) {
        mp_obj_list_set_len(mp_sys_path, 0);
        for (size_t i = 0; i < n; ++i) mp_obj_list_append(mp_sys_path, mp_obj_new_str(paths[i], strlen(paths[i])));
        nlr_pop();
    }
}
/* 0 ok, 1 eccezione (stampata), 2 KeyboardInterrupt, 3 SystemExit. name: il file negli errori
 * ("<stdin>" per la SHELL). Uno script gira come __main__ con __file__ = name. */
int pc_py_glue_exec(const char *src, size_t len, int single, const char *name) {
    nlr_buf_t nlr;
    if (nlr_push(&nlr) == 0) {
        const qstr qname = name && name[0] ? qstr_from_str(name) : MP_QSTR__lt_stdin_gt_;
        pc_py_check_source(qname, src, len);              /* come CPython: il sorgente e' UTF-8 */
        mp_lexer_t *lex = mp_lexer_new_from_str_len(qname, src, len, 0);
        qstr source_name = lex->source_name;
        if (!single) mp_store_global(MP_QSTR___file__, MP_OBJ_NEW_QSTR(source_name));
        mp_parse_tree_t parse_tree = mp_parse(lex, single ? MP_PARSE_SINGLE_INPUT : MP_PARSE_FILE_INPUT);
        mp_obj_t fun = mp_compile(&parse_tree, source_name, single);
        mp_call_function_0(fun);
        nlr_pop();
        return 0;
    }
    mp_obj_t exc = MP_OBJ_FROM_PTR(nlr.ret_val);
    const mp_obj_type_t *type = mp_obj_get_type(exc);
    if (mp_obj_is_subclass_fast(MP_OBJ_FROM_PTR(type), MP_OBJ_FROM_PTR(&mp_type_SystemExit))) return 3;
    const int kbd = mp_obj_is_subclass_fast(MP_OBJ_FROM_PTR(type), MP_OBJ_FROM_PTR(&mp_type_KeyboardInterrupt));
    /* le cornici (file, riga) dalla piu' interna: il traceback le tiene in terne (file, riga, blocco) */
    size_t n = 0, *values = NULL;
    mp_obj_exception_get_traceback(exc, &n, &values);
    for (size_t i = 0; i + 2 < n; i += 3) pc_py_error_frame(qstr_str((qstr)values[i]), (int)values[i + 1]);
    pc_py_error_output(1);
    mp_obj_print_exception(&mp_plat_print, exc);
    pc_py_error_output(0);
    return kbd ? 2 : 1;
}
void pc_py_glue_interrupt(void) { mp_sched_keyboard_interrupt(); }
int pc_py_glue_continue(const char *text) { return mp_repl_continue_with_input(text) ? 1 : 0; }
void pc_py_glue_raise_interrupt(void) { mp_raise_type(&mp_type_KeyboardInterrupt); }

void gc_collect(void) {
    gc_collect_start();
    gc_helper_collect_regs_and_stack();
    gc_collect_end();
}
void nlr_jump_fail(void *val) {
    (void)val;
    pc_py_fatal();
    for (;;) {
    }
}

/* v1.22.0: import dei file .py (CODE/PY, LIB/PY e i moduli turtle e matplotl scritti in
 * Python): python_port.cpp risolve i percorsi di sys.path e legge i file. */
int pc_py_file_stat(const char *path);                         /* 0 nessuno, 1 file, 2 cartella */
long pc_py_file_size(const char *path);                         /* -1 se non c'e' */
int pc_py_file_read(const char *path, char *buf, size_t len);   /* 1 letto */
mp_import_stat_t mp_import_stat(const char *path) {
    switch (pc_py_file_stat(path)) {
    case 1: return MP_IMPORT_STAT_FILE;
    case 2: return MP_IMPORT_STAT_DIR;
    default: return MP_IMPORT_STAT_NO_EXIST;
    }
}
mp_lexer_t *mp_lexer_new_from_file(qstr filename) {
    const char *path = qstr_str(filename);
    const long n = pc_py_file_size(path);
    if (n < 0) mp_raise_OSError(MP_ENOENT);
    const size_t len = (size_t)n;
    char *buf = m_new(char, len ? len : 1);
    if (!pc_py_file_read(path, buf, len)) {
        m_del(char, buf, len ? len : 1);
        mp_raise_OSError(MP_EIO);
    }
    pc_py_check_source(filename, buf, len);
    return mp_lexer_new_from_str_len(filename, buf, len, len ? len : 1);
}
