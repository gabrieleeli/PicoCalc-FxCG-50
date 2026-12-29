@ Schermo, tastiera e tartaruga di Giac: finti (la prova usa solo il motore).
.syntax unified
.thumb
.text
.global GetKey
.thumb_func
GetKey: movs r0,#0
bx lr
.weak _Z14on_key_pressedv
.thumb_func
_Z14on_key_pressedv: movs r0,#0
bx lr
.global _Z9read_nandz
.thumb_func
_Z9read_nandz: movs r0,#0
bx lr
.global _ZN4giac10select_varEPKNS_7contextE
.thumb_func
_ZN4giac10select_varEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac11showCatalogEPciiPKNS_7contextE
.thumb_func
_ZN4giac11showCatalogEPciiPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac12_efface_logoERKNS_3genEPKNS_7contextE
.thumb_func
_ZN4giac12_efface_logoERKNS_3genEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac12turtle_stateEPKNS_7contextE
.thumb_func
_ZN4giac12turtle_stateEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac14_tourne_droiteERKNS_3genEPKNS_7contextE
.thumb_func
_ZN4giac14_tourne_droiteERKNS_3genEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac14_tourne_gaucheERKNS_3genEPKNS_7contextE
.thumb_func
_ZN4giac14_tourne_gaucheERKNS_3genEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac15pari_galoisconjERKNS_3genERNS_15dbgprint_vectorIS0_EEPKNS_7contextE
.thumb_func
_ZN4giac15pari_galoisconjERKNS_3genERNS_15dbgprint_vectorIS0_EEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac5_rondERKNS_3genEPKNS_7contextE
.thumb_func
_ZN4giac5_rondERKNS_3genEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac6_ecrisERKNS_3genEPKNS_7contextE
.thumb_func
_ZN4giac6_ecrisERKNS_3genEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac6turtleEv
.thumb_func
_ZN4giac6turtleEv: movs r0,#0
bx lr
.global _ZN4giac9_positionERKNS_3genEPKNS_7contextE
.thumb_func
_ZN4giac9_positionERKNS_3genEPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4giac9inputlineEPKcS1_RNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEEbiPKNS_7contextE
.thumb_func
_ZN4giac9inputlineEPKcS1_RNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEEbiPKNS_7contextE: movs r0,#0
bx lr
.global _ZN4xcas11dConsolePutEPKc
.thumb_func
_ZN4xcas11dConsolePutEPKc: movs r0,#0
bx lr
.global _ZN4xcas11displaylogoEv
.thumb_func
_ZN4xcas11displaylogoEv: movs r0,#0
bx lr
.global _ZN4xcas12Console_DispEiPKN4giac7contextE
.thumb_func
_ZN4xcas12Console_DispEiPKN4giac7contextE: movs r0,#0
bx lr
.global _ZN4xcas12displaygraphERKN4giac3genES3_PKNS0_7contextE
.thumb_func
_ZN4xcas12displaygraphERKN4giac3genES3_PKNS0_7contextE: movs r0,#0
bx lr
.global _ZN4xcas12save_sessionEPKN4giac7contextEi
.thumb_func
_ZN4xcas12save_sessionEPKN4giac7contextEi: movs r0,#0
bx lr
.global _ZN4xcas15Console_GetLineEPKN4giac7contextE
.thumb_func
_ZN4xcas15Console_GetLineEPKN4giac7contextE: movs r0,#0
bx lr
.global _ZN4xcas15Console_NewLineEii
.thumb_func
_ZN4xcas15Console_NewLineEii: movs r0,#0
bx lr
.global _ZN4xcas3eqwERKN4giac3genEbPKNS0_7contextE
.thumb_func
_ZN4xcas3eqwERKN4giac3genEbPKNS0_7contextE: movs r0,#0
bx lr
.global _ZN4xcas3runEPKciPKN4giac7contextE
.thumb_func
_ZN4xcas3runEPKciPKN4giac7contextE: movs r0,#0
bx lr
.global _ZN4xcas8texteditEPcibPKN4giac7contextEPKc
.thumb_func
_ZN4xcas8texteditEPcibPKN4giac7contextEPKc: movs r0,#0
bx lr
.global _heap_size
.thumb_func
_heap_size: movs r0,#0
bx lr
.global disable_back_interrupt
.thumb_func
disable_back_interrupt: movs r0,#0
bx lr
.global enable_back_interrupt
.thumb_func
enable_back_interrupt: movs r0,#0
bx lr
.global file_exists
.thumb_func
file_exists: movs r0,#0
bx lr
.global getkey
.thumb_func
getkey: movs r0,#0
bx lr
.global inexammode
.thumb_func
inexammode: movs r0,#0
bx lr
.global nspirelua
.thumb_func
nspirelua: movs r0,#0
bx lr
.global numworks_draw_string
.thumb_func
numworks_draw_string: movs r0,#0
bx lr
.global numworks_draw_string_small
.thumb_func
numworks_draw_string_small: movs r0,#0
bx lr
.global numworks_fill_rect
.thumb_func
numworks_fill_rect: movs r0,#0
bx lr
.global numworks_get_pixel
.thumb_func
numworks_get_pixel: movs r0,#0
bx lr
.global numworks_hide_graph
.thumb_func
numworks_hide_graph: movs r0,#0
bx lr
.global numworks_set_pixel
.thumb_func
numworks_set_pixel: movs r0,#0
bx lr
.global numworks_wait_1ms
.thumb_func
numworks_wait_1ms: movs r0,#0
bx lr
.global read_file
.thumb_func
read_file: movs r0,#0
bx lr
.global select_item
.thumb_func
select_item: movs r0,#0
bx lr
.global sync_screen
.thumb_func
sync_screen: movs r0,#0
bx lr
.section .rodata
.balign 8
dummy: .space 64
pdummy: .word dummy,0,0,0
.global _ZN4giac10at_forwardE
_ZN4giac10at_forwardE: .word dummy
.global _ZN4giac10at_headingE
_ZN4giac10at_headingE: .word dummy
.global _ZN4giac10at_towardsE
_ZN4giac10at_towardsE: .word dummy
.global _ZN4giac11at_backwardE
_ZN4giac11at_backwardE: .word dummy
.global _ZN4giac11at_pencolorE
_ZN4giac11at_pencolorE: .word dummy
.global _ZN4giac11at_positionE
_ZN4giac11at_positionE: .word dummy
.global _ZN4giac13at_hideturtleE
_ZN4giac13at_hideturtleE: .word dummy
.global _ZN4giac13at_showturtleE
_ZN4giac13at_showturtleE: .word dummy
.global _ZN4giac14at_clearscreenE
_ZN4giac14at_clearscreenE: .word dummy
.global _ZN4giac14at_leve_crayonE
_ZN4giac14at_leve_crayonE: .word dummy
.global _ZN4giac14at_pari_unlockE
_ZN4giac14at_pari_unlockE: .word dummy
.global _ZN4giac14at_pas_de_coteE
_ZN4giac14at_pas_de_coteE: .word dummy
.global _ZN4giac15at_cache_tortueE
_ZN4giac15at_cache_tortueE: .word dummy
.global _ZN4giac15at_turtle_stackE
_ZN4giac15at_turtle_stackE: .word dummy
.global _ZN4giac16at_baisse_crayonE
_ZN4giac16at_baisse_crayonE: .word dummy
.global _ZN4giac16at_current_sheetE
_ZN4giac16at_current_sheetE: .word dummy
.global _ZN4giac16at_disque_centreE
_ZN4giac16at_disque_centreE: .word dummy
.global _ZN4giac16at_montre_tortueE
_ZN4giac16at_montre_tortueE: .word dummy
.global _ZN4giac16at_tourne_droiteE
_ZN4giac16at_tourne_droiteE: .word dummy
.global _ZN4giac16at_tourne_gaucheE
_ZN4giac16at_tourne_gaucheE: .word dummy
.global _ZN4giac17at_dessine_tortueE
_ZN4giac17at_dessine_tortueE: .word dummy
.global _ZN4giac17at_triangle_pleinE
_ZN4giac17at_triangle_pleinE: .word dummy
.global _ZN4giac18at_polygone_rempliE
_ZN4giac18at_polygone_rempliE: .word dummy
.global _ZN4giac18at_rectangle_pleinE
_ZN4giac18at_rectangle_pleinE: .word dummy
.global _ZN4giac18giac_aide_locationE
_ZN4giac18giac_aide_locationE: .word dummy
.global _ZN4giac21at_fin_enregistrementE
_ZN4giac21at_fin_enregistrementE: .word dummy
.global _ZN4giac23at_debut_enregistrementE
_ZN4giac23at_debut_enregistrementE: .word dummy
.global _ZN4giac6at_capE
_ZN4giac6at_capE: .word dummy
.global _ZN4giac7at_jumpE
_ZN4giac7at_jumpE: .word dummy
.global _ZN4giac7at_pariE
_ZN4giac7at_pariE: .word dummy
.global _ZN4giac7at_rondE
_ZN4giac7at_rondE: .word dummy
.global _ZN4giac7at_skipE
_ZN4giac7at_skipE: .word dummy
.global _ZN4giac7at_versE
_ZN4giac7at_versE: .word dummy
.global _ZN4giac8at_ecrisE
_ZN4giac8at_ecrisE: .word dummy
.global _ZN4giac8at_penupE
_ZN4giac8at_penupE: .word dummy
.global _ZN4giac8at_sauteE
_ZN4giac8at_sauteE: .word dummy
.global _ZN4giac8at_signeE
_ZN4giac8at_signeE: .word dummy
.global _ZN4giac8at_speedE
_ZN4giac8at_speedE: .word dummy
.global _ZN4giac9at_avanceE
_ZN4giac9at_avanceE: .word dummy
.global _ZN4giac9at_crayonE
_ZN4giac9at_crayonE: .word dummy
.global _ZN4giac9at_disqueE
_ZN4giac9at_disqueE: .word dummy
.global _ZN4giac9at_effaceE
_ZN4giac9at_effaceE: .word dummy
.global _ZN4giac9at_reculeE
_ZN4giac9at_reculeE: .word dummy
.global _ZN4giac9at_repeteE
_ZN4giac9at_repeteE: .word dummy
.global _ZN4giac9turtleptrE
_ZN4giac9turtleptrE: .word dummy
.global _ZN4xcas13dconsole_modeE
_ZN4xcas13dconsole_modeE: .word 0,0
.global exam_mode
exam_mode: .word 0,0
.global lang
lang: .word 0,0
.global nspire_exam_mode
nspire_exam_mode: .word 0,0
.global on_key_enabled
on_key_enabled: .word 1,0
.global warn_nr
warn_nr: .word 0,0
