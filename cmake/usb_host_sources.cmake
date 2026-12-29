# v1.31.0, solo Pimoroni Pico Plus 2 W: la parte host di TinyUSB per il cavo USB-C - USB-C fra
# due PicoCalc (src/platform/pico/usb_pico.cpp).
#
# Il driver dell'SDK (hcd_rp2040.c) chiama panic() in casi che qui sono normali: basta staccare
# il cavo mentre una trama e' in viaggio. Si compila una copia che in quei casi va avanti: la
# trama persa la ripete Link, e un cavo staccato diventa «Com ERROR». Se una versione dell'SDK
# cambia quelle righe la configurazione si ferma qui, invece di compilare altro.
function(_swap from to)                       # una funzione: in una macro le \n del testo diventerebbero a capo
  string(FIND "${_hcd}" "${from}" _at)
  if(_at EQUAL -1)
    message(FATAL_ERROR "hcd_rp2040.c dell'SDK e' cambiato: manca <<${from}>> (cmake/usb_host_sources.cmake)")
  endif()
  string(REPLACE "${from}" "${to}" _new "${_hcd}")
  set(_hcd "${_new}" PARENT_SCOPE)
endfunction()
function(fxai_usb_host_sources out)
  set(_tusb ${PICO_SDK_PATH}/lib/tinyusb/src)
  file(READ ${_tusb}/portable/raspberrypi/rp2040/hcd_rp2040.c _hcd)
  _swap([[panic("Invalid speed\n")]] [[return TUSB_SPEED_FULL]])
  _swap([[panic("hcd_clear_stall")]] [[return false]])
  _swap([[panic("Data Seq Error \n")]] [[(void) 0]])
  _swap([[panic("Unhandled IRQ 0x%x\n", (uint) (status ^ handled))]] [[(void) 0]])
  _swap([[panic("Unhandled buffer %d\n", remaining_buffers)]] [[usb_hw_clear->buf_status = remaining_buffers]])
  # fine di un trasferimento gia' chiuso (dispositivo appena tolto)
  _swap([[  // EP may have been stalled?
  assert(ep->active);]] [[  if (!ep->active) return;]])
  set(_copy ${CMAKE_CURRENT_BINARY_DIR}/usb_host/hcd_rp2040_link.c)
  file(CONFIGURE OUTPUT ${_copy} CONTENT "${_hcd}" @ONLY)
  set(${out} ${_copy} ${_tusb}/host/usbh.c ${_tusb}/class/cdc/cdc_host.c PARENT_SCOPE)
endfunction()
