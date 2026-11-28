/* Modulo "casioplot" per la PicoCalc FxCG-50 (v1.17.0; v1.22.0 completo): i nomi
 * e il comportamento delle funzioni seguono la descrizione del manuale fx-CG50
 * (cap. 17-18...17-23); implementazione scritta per questo progetto. Il disegno
 * passa a python_port.cpp (pc_py_* in C), che lo inoltra alla tela di 384 x 192
 * punti della modalita' Python. Le funzioni con "_" davanti sono private dei
 * moduli turtle e matplotl (scritti in Python). */
#include <string.h>
#include "py/runtime.h"
#include "py/obj.h"

void pc_py_set_pixel(int x, int y, int r, int g, int b);
int pc_py_get_pixel(int x, int y, int *r, int *g, int *b);
void pc_py_draw_string(int x, int y, const char *s, int r, int g, int b, int size);
void pc_py_clear_screen(void);
void pc_py_show_screen(void);
void pc_py_line(int x0, int y0, int x1, int y1, int r, int g, int b, int width);
void pc_py_rect(int x, int y, int w, int h, int r, int g, int b);
void pc_py_turtle(mp_float_t x, mp_float_t y, mp_float_t heading, int visible, int r, int g, int b);
int pc_py_text_width(const char *s, int size);
int pc_py_text_height(int size);
int pc_py_read_line(char *buf, int max);
void pc_py_glue_raise_interrupt(void);

/* Colore: lista o tupla di tre interi 0-255 (17-22). */
static void color_of(mp_obj_t c, int *r, int *g, int *b) {
    if (!mp_obj_is_type(c, &mp_type_tuple) && !mp_obj_is_type(c, &mp_type_list))
        mp_raise_TypeError(MP_ERROR_TEXT("color must be a tuple or a list (R, G, B)"));
    size_t n;
    mp_obj_t *items;
    mp_obj_get_array(c, &n, &items);
    if (n != 3) mp_raise_ValueError(MP_ERROR_TEXT("color must have 3 values (R, G, B)"));
    int v[3];
    for (int i = 0; i < 3; ++i) {
        v[i] = mp_obj_get_int(items[i]);
        if (v[i] < 0 || v[i] > 255) mp_raise_ValueError(MP_ERROR_TEXT("color values must be between 0 and 255"));
    }
    *r = v[0];
    *g = v[1];
    *b = v[2];
}
/* "small", "medium" (predefinita), "large" */
static int size_of(mp_obj_t s) {
    const char *t = mp_obj_str_get_str(s);
    if (!strcmp(t, "small")) return 0;
    if (!strcmp(t, "medium")) return 1;
    if (!strcmp(t, "large")) return 2;
    mp_raise_ValueError(MP_ERROR_TEXT("size must be 'small', 'medium' or 'large'"));
}
static mp_obj_t casioplot_set_pixel(size_t n_args, const mp_obj_t *args) {
    int r = 0, g = 0, b = 0;
    if (n_args > 2) color_of(args[2], &r, &g, &b);
    pc_py_set_pixel(mp_obj_get_int(args[0]), mp_obj_get_int(args[1]), r, g, b);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(casioplot_set_pixel_obj, 2, 3, casioplot_set_pixel);
static mp_obj_t casioplot_get_pixel(mp_obj_t x, mp_obj_t y) {
    int r, g, b;
    if (!pc_py_get_pixel(mp_obj_get_int(x), mp_obj_get_int(y), &r, &g, &b)) return mp_const_none;
    mp_obj_t t[3] = {mp_obj_new_int(r), mp_obj_new_int(g), mp_obj_new_int(b)};
    return mp_obj_new_tuple(3, t);
}
static MP_DEFINE_CONST_FUN_OBJ_2(casioplot_get_pixel_obj, casioplot_get_pixel);
static mp_obj_t casioplot_draw_string(size_t n_args, const mp_obj_t *args) {
    int r = 0, g = 0, b = 0, size = 1;
    if (n_args > 3) color_of(args[3], &r, &g, &b);
    if (n_args > 4) size = size_of(args[4]);
    const int x = mp_obj_get_int(args[0]), y = mp_obj_get_int(args[1]);
    const char *s = mp_obj_str_get_str(args[2]);
    pc_py_draw_string(x, y, s, r, g, b, size);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(casioplot_draw_string_obj, 3, 5, casioplot_draw_string);
static mp_obj_t casioplot_clear_screen(void) { pc_py_clear_screen(); return mp_const_none; }
static MP_DEFINE_CONST_FUN_OBJ_0(casioplot_clear_screen_obj, casioplot_clear_screen);
static mp_obj_t casioplot_show_screen(void) { pc_py_show_screen(); return mp_const_none; }
static MP_DEFINE_CONST_FUN_OBJ_0(casioplot_show_screen_obj, casioplot_show_screen);

/* _line(x0, y0, x1, y1, color[, width]) */
static mp_obj_t casioplot_line(size_t n_args, const mp_obj_t *args) {
    int r, g, b;
    color_of(args[4], &r, &g, &b);
    const int w = n_args > 5 ? mp_obj_get_int(args[5]) : 1;
    pc_py_line(mp_obj_get_int(args[0]), mp_obj_get_int(args[1]), mp_obj_get_int(args[2]), mp_obj_get_int(args[3]), r, g, b, w);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(casioplot_line_obj, 5, 6, casioplot_line);
/* _rect(x, y, w, h, color): rettangolo pieno */
static mp_obj_t casioplot_rect(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    int r, g, b;
    color_of(args[4], &r, &g, &b);
    pc_py_rect(mp_obj_get_int(args[0]), mp_obj_get_int(args[1]), mp_obj_get_int(args[2]), mp_obj_get_int(args[3]), r, g, b);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(casioplot_rect_obj, 5, 5, casioplot_rect);
/* _turtle(x, y, heading, visible, color): la tartaruga sopra la tela (coordinate della tela) */
static mp_obj_t casioplot_turtle(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    int r, g, b;
    color_of(args[4], &r, &g, &b);
    pc_py_turtle(mp_obj_get_float(args[0]), mp_obj_get_float(args[1]), mp_obj_get_float(args[2]), mp_obj_is_true(args[3]), r, g, b);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(casioplot_turtle_obj, 5, 5, casioplot_turtle);
/* _text_size(s[, size]) -> (larghezza, altezza) nella tela */
static mp_obj_t casioplot_text_size(size_t n_args, const mp_obj_t *args) {
    const int size = n_args > 1 ? size_of(args[1]) : 1;
    mp_obj_t t[2] = {mp_obj_new_int(pc_py_text_width(mp_obj_str_get_str(args[0]), size)), mp_obj_new_int(pc_py_text_height(size))};
    return mp_obj_new_tuple(2, t);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(casioplot_text_size_obj, 1, 2, casioplot_text_size);

// input([prompt]): la riga digitata nella console (la modalita' sospende lo
// script finche' l'utente non preme EXE).
static mp_obj_t pc_input(size_t n_args, const mp_obj_t *args) {
    if (n_args == 1) mp_obj_print(args[0], PRINT_STR);
    char buf[256];
    const int n = pc_py_read_line(buf, sizeof buf);
    if (n == -2) pc_py_glue_raise_interrupt();   /* AC durante input() */
    if (n < 0) mp_raise_type(&mp_type_EOFError);
    return mp_obj_new_str(buf, (size_t)n);
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pc_input_obj, 0, 1, pc_input);

static const mp_rom_map_elem_t casioplot_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_casioplot) },
    { MP_ROM_QSTR(MP_QSTR_set_pixel), MP_ROM_PTR(&casioplot_set_pixel_obj) },
    { MP_ROM_QSTR(MP_QSTR_get_pixel), MP_ROM_PTR(&casioplot_get_pixel_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_string), MP_ROM_PTR(&casioplot_draw_string_obj) },
    { MP_ROM_QSTR(MP_QSTR_clear_screen), MP_ROM_PTR(&casioplot_clear_screen_obj) },
    { MP_ROM_QSTR(MP_QSTR_show_screen), MP_ROM_PTR(&casioplot_show_screen_obj) },
    { MP_ROM_QSTR(MP_QSTR__line), MP_ROM_PTR(&casioplot_line_obj) },
    { MP_ROM_QSTR(MP_QSTR__rect), MP_ROM_PTR(&casioplot_rect_obj) },
    { MP_ROM_QSTR(MP_QSTR__turtle), MP_ROM_PTR(&casioplot_turtle_obj) },
    { MP_ROM_QSTR(MP_QSTR__text_size), MP_ROM_PTR(&casioplot_text_size_obj) },
};
static MP_DEFINE_CONST_DICT(casioplot_globals, casioplot_globals_table);
const mp_obj_module_t casioplot_module = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&casioplot_globals,
};
MP_REGISTER_MODULE(MP_QSTR_casioplot, casioplot_module);
