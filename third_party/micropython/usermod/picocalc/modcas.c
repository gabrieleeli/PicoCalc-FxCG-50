// Modulo _cas (v1.34.0, scritto per il progetto): un solo ingresso verso il CAS della PicoCalc.
// Il modulo «cas» e' src/python_modules/cas.py. Il calcolo gira sulla pila del CAS e cede il
// controllo al ciclo del firmware come la VM: AC diventa KeyboardInterrupt.
#include "py/runtime.h"
#include "py/objstr.h"

int pc_py_cas_run(const char *text, size_t len, int flags, const char **out, size_t *out_len);
void pc_py_glue_raise_interrupt(void);

// _cas.run(text, flags) -> str: stato, risultato, valore, messaggio, note e passaggi separati da \x1f.
static mp_obj_t cas_run(mp_obj_t text_in, mp_obj_t flags_in) {
    size_t len;
    const char *text = mp_obj_str_get_data(text_in, &len);
    const char *out = NULL;
    size_t out_len = 0;
    const int code = pc_py_cas_run(text, len, mp_obj_get_int(flags_in), &out, &out_len);
    if (code == -2) pc_py_glue_raise_interrupt();   /* AC durante il calcolo */
    if (code == -3) mp_raise_type(&mp_type_MemoryError);
    if (code < 0) mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("CAS non disponibile"));
    return mp_obj_new_str(out, out_len);
}
static MP_DEFINE_CONST_FUN_OBJ_2(cas_run_obj, cas_run);

static const mp_rom_map_elem_t cas_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR__cas) },
    { MP_ROM_QSTR(MP_QSTR_run), MP_ROM_PTR(&cas_run_obj) },
};
static MP_DEFINE_CONST_DICT(cas_globals, cas_globals_table);
const mp_obj_module_t pc_cas_module = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&cas_globals,
};
MP_REGISTER_MODULE(MP_QSTR__cas, pc_cas_module);
