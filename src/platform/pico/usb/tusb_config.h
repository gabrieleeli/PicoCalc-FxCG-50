#pragma once
// Configurazione di TinyUSB della Pimoroni Pico Plus 2 W (v1.31.0), al posto di quella di
// pico_stdio_usb: la stessa seriale CDC con l'interfaccia di reset di picotool, piu' il disco
// USB (classe MSC, solo dopo F1 USB Flash) e il ruolo di host con la classe CDC (solo durante
// una trasmissione a un'altra PicoCalc sul cavo USB-C - USB-C). Il controllore e' uno: i due
// ruoli non sono mai attivi insieme (usb_pico.cpp), e all'avvio c'e' solo il dispositivo.
// Il Pico 2 W congelato usa la configurazione dell'SDK.
#include "pico/stdio_usb.h"

#define CFG_TUSB_RHPORT0_MODE   (OPT_MODE_DEVICE)

// ---- dispositivo, come pico_stdio_usb
#define CFG_TUD_CDC             (1)
#define CFG_TUD_CDC_RX_BUFSIZE  (256)
#define CFG_TUD_CDC_TX_BUFSIZE  (256)
#define CFG_TUD_CDC_EP_BUFSIZE  (64)
#if !PICO_STDIO_USB_RESET_INTERFACE_SUPPORT_MS_OS_20_DESCRIPTOR
#define CFG_TUD_VENDOR            (0)
#else
#define CFG_TUD_VENDOR            (1)
#define CFG_TUD_VENDOR_RX_BUFSIZE (256)
#define CFG_TUD_VENDOR_TX_BUFSIZE (256)
#endif
#define CFG_TUD_MSC             (1)
#define CFG_TUD_MSC_EP_BUFSIZE  (2048)

// ---- host: una sola PicoCalc, niente hub
#define CFG_TUH_ENABLED         (1)
#define CFG_TUH_DEVICE_MAX      (1)
#define CFG_TUH_CDC             (1)
#define CFG_TUH_CDC_RX_BUFSIZE  (512)
#define CFG_TUH_CDC_TX_BUFSIZE  (512)
#define CFG_TUH_ENUMERATION_BUFSIZE (256)
// DTR e RTS appena riconosciuta: la seriale dell'altra PicoCalc risponde solo con DTR.
#define CFG_TUH_CDC_LINE_CONTROL_ON_ENUM (0x03)
