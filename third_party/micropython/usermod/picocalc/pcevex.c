/* exec(), eval() e compile() della PicoCalc FxCG-50 (v1.22.0).
 *
 * Derivati da py/builtinevex.c di MicroPython v1.24.1 (licenza MIT, Copyright (c)
 * 2013-2015 Damien P. George, third_party/micropython/LICENSE) con una sola
 * aggiunta: il sorgente deve essere UTF-8 valido come in CPython (SyntaxError
 * altrimenti). Un letterale di stringa con byte non validi creerebbe una str non
 * valida e MicroPython, indicizzandola, leggerebbe oltre la sua fine (trovato da
 * fuzz_python). Le funzioni del nucleo sono spente in mpconfigport.h
 * (MICROPY_PY_BUILTINS_EVAL_EXEC e MICROPY_PY_BUILTINS_COMPILE a 0) e queste
 * prendono il loro posto in builtins (MICROPY_PORT_BUILTINS), anche come
 * builtins.exec. Lo stesso controllo vale per gli script, le righe della SHELL e
 * i moduli importati (pyglue.c). */
#include "py/builtin.h"
#include "py/compile.h"
#include "py/objfun.h"
#include "py/parse.h"
#include "py/runtime.h"

/* Il primo byte non valido di src (strict come il decodificatore di CPython:
 * niente forme lunghe, surrogati o valori oltre U+10FFFF): SyntaxError con la riga
 * e la cornice (file, riga) per il traceback. */
void pc_py_check_source(qstr source_name, const char *src, size_t len) {
    const unsigned char *p = (const unsigned char *)src, *end = p + len;
    size_t line = 1;
    while (p < end) {
        const unsigned char c = *p;
        if (c < 0x80) {
            if (c == '\n') ++line;
            ++p;
            continue;
        }
        size_t need = 0;
        unsigned char lo = 0x80, hi = 0xBF;          /* intervallo del secondo byte */
        if (c >= 0xC2 && c <= 0xDF) need = 1;
        else if (c >= 0xE0 && c <= 0xEF) { need = 2; if (c == 0xE0) lo = 0xA0; if (c == 0xED) hi = 0x9F; }
        else if (c >= 0xF0 && c <= 0xF4) { need = 3; if (c == 0xF0) lo = 0x90; if (c == 0xF4) hi = 0x8F; }
        int ok = need > 0 && (size_t)(end - p) > need && p[1] >= lo && p[1] <= hi;
        for (size_t k = 2; ok && k <= need; ++k) ok = (p[k] & 0xC0) == 0x80;
        if (!ok) {
            mp_obj_t exc = mp_obj_new_exception_msg_varg(&mp_type_SyntaxError,
                MP_ERROR_TEXT("Non-UTF-8 code starting with '\\x%02x' on line %u"), (unsigned)c, (unsigned)line);
            mp_obj_exception_add_traceback(exc, source_name, line, MP_QSTRnull);
            nlr_raise(exc);
        }
        p += need + 1;
    }
}

typedef struct _pc_obj_code_t {
    mp_obj_base_t base;
    mp_obj_t module_fun;
} pc_obj_code_t;

static MP_DEFINE_CONST_OBJ_TYPE(
    pc_type_code,
    MP_QSTR_code,
    MP_TYPE_FLAG_NONE
    );

static mp_obj_t code_execute(pc_obj_code_t *self, mp_obj_dict_t *globals, mp_obj_dict_t *locals) {
    nlr_jump_callback_node_globals_locals_t ctx;
    ctx.globals = mp_globals_get();
    ctx.locals = mp_locals_get();
    mp_globals_set(globals);
    mp_locals_set(locals);
    nlr_push_jump_callback(&ctx.callback, mp_globals_locals_set_from_nlr_jump_callback);
    /* compile() passa NULL come globals a mp_parse_compile_execute: si mettono ora */
    if (mp_obj_is_type(self->module_fun, &mp_type_fun_bc)) {
        mp_obj_fun_bc_t *fun_bc = MP_OBJ_TO_PTR(self->module_fun);
        ((mp_module_context_t *)fun_bc->context)->module.globals = globals;
    }
    mp_obj_t ret = mp_call_function_0(self->module_fun);
    nlr_pop_jump_callback(true);
    return ret;
}

static mp_obj_t pc_compile(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    size_t str_len;
    const char *str = mp_obj_str_get_data(args[0], &str_len);
    qstr filename = mp_obj_str_get_qstr(args[1]);
    pc_py_check_source(filename, str, str_len);
    mp_lexer_t *lex = mp_lexer_new_from_str_len(filename, str, str_len, 0);
    qstr mode = mp_obj_str_get_qstr(args[2]);
    mp_parse_input_kind_t parse_input_kind;
    switch (mode) {
        case MP_QSTR_single:
            parse_input_kind = MP_PARSE_SINGLE_INPUT;
            break;
        case MP_QSTR_exec:
            parse_input_kind = MP_PARSE_FILE_INPUT;
            break;
        case MP_QSTR_eval:
            parse_input_kind = MP_PARSE_EVAL_INPUT;
            break;
        default:
            mp_raise_ValueError(MP_ERROR_TEXT("bad compile mode"));
    }
    /* solo compilato (mp_parse_compile_execute esegue: il suo ramo "compile" esiste solo con
     * MICROPY_PY_BUILTINS_COMPILE, spento qui); le globals si mettono in code_execute */
    pc_obj_code_t *code = mp_obj_malloc(pc_obj_code_t, &pc_type_code);
    const qstr source_name = lex->source_name;
    mp_parse_tree_t parse_tree = mp_parse(lex, parse_input_kind);
    code->module_fun = mp_compile(&parse_tree, source_name, parse_input_kind == MP_PARSE_SINGLE_INPUT);
    return MP_OBJ_FROM_PTR(code);
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pc_compile_obj, 3, 6, pc_compile);

static mp_obj_t eval_exec_helper(size_t n_args, const mp_obj_t *args, mp_parse_input_kind_t parse_input_kind) {
    mp_obj_dict_t *globals = mp_globals_get();
    mp_obj_dict_t *locals = mp_locals_get();
    for (size_t i = 1; i < 3 && i < n_args; ++i) {
        if (args[i] != mp_const_none) {
            if (!mp_obj_is_type(args[i], &mp_type_dict)) {
                mp_raise_TypeError(NULL);
            }
            locals = MP_OBJ_TO_PTR(args[i]);
            if (i == 1) {
                globals = locals;
            }
        }
    }
    if (mp_obj_is_type(args[0], &pc_type_code)) {
        return code_execute(MP_OBJ_TO_PTR(args[0]), globals, locals);
    }
    mp_buffer_info_t bufinfo;
    mp_get_buffer_raise(args[0], &bufinfo, MP_BUFFER_READ);
    pc_py_check_source(MP_QSTR__lt_string_gt_, bufinfo.buf, bufinfo.len);
    mp_lexer_t *lex = mp_lexer_new_from_str_len(MP_QSTR__lt_string_gt_, bufinfo.buf, bufinfo.len, 0);
    return mp_parse_compile_execute(lex, parse_input_kind, globals, locals);
}

static mp_obj_t pc_eval(size_t n_args, const mp_obj_t *args) {
    return eval_exec_helper(n_args, args, MP_PARSE_EVAL_INPUT);
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pc_eval_obj, 1, 3, pc_eval);

static mp_obj_t pc_exec(size_t n_args, const mp_obj_t *args) {
    return eval_exec_helper(n_args, args, MP_PARSE_FILE_INPUT);
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pc_exec_obj, 1, 3, pc_exec);
