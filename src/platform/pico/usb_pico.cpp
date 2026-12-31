// Porta USB-C del modulo (v1.31.0, solo Pimoroni Pico Plus 2 W): tre usi, uno alla volta.
//
//  * normale: la seriale di pico_stdio_usb con l'interfaccia di reset di picotool, identica a
//    prima (stessi VID, PID e nomi);
//  * disco: dopo F1 USB Flash la porta si scollega e si ripresenta come disco (classe MSC). La
//    seriale non c'e' e tud_task() gira nel ciclo principale, quindi anche le letture e le
//    scritture della microSD: il firmware e il PC non la usano mai insieme;
//  * host: durante una trasmissione con CABLE = USB C-C il controllore fa da host e vede
//    l'altra PicoCalc come una seriale CDC. Non da' tensione alla porta: le due PicoCalc hanno
//    ognuna la sua batteria.
//
// Da provare su una PicoCalc: HW-571 (cavo tra due), HW-574 (disco), docs/HARDWARE_TEST_v1.31.0.md.
#include "board_port.hpp"
#include "app.hpp"
#include "fatfs_store.hpp"
#include "link_protocol.hpp"
#include "usb_disk.hpp"
#include "pico/stdio_usb.h"
#include "pico/stdio_usb/reset_interface.h"
#include "pico/stdlib.h"
#include "pico/unique_id.h"
#include "tusb.h"
#include <cstdio>
#include <cstring>

#ifndef FXAI_VERSION_STRING
#define FXAI_VERSION_STRING "dev"
#endif

namespace board {
fx::files::FatFsFileSystem& sdFileSystem();                    // sd_spi_pico.cpp
namespace {
enum class Use : std::uint8_t { Serial, Disk, Host };
volatile Use use = Use::Serial;
constexpr std::uint32_t DetachMs = 300;                        // il PC vede il distacco
constexpr std::uint32_t MountMs = 10'000, GoneMs = 1'500;

// ---- disco
fx::usbdisk::Disk* disk = nullptr;
bool wasMounted = false, stopped = false;
std::uint32_t diskAt = 0, goneAt = 0;

void pump(std::uint32_t ms) { const std::uint32_t t0 = board::millis(); while (board::millis() - t0 < ms) { tud_task(); sleep_ms(1); } }
// La porta si scollega e TinyUSB si spegne: chi viene dopo riparte da capo. Senza spegnerlo,
// tud_mounted() resterebbe vero con la configurazione di prima fino al reset del bus.
void detach() {
    if (use == Use::Serial) stdio_usb_deinit();                // ferma anche il suo lavoro in sottofondo
    tud_disconnect();
    pump(DetachMs);
    tud_deinit(0);
}
// Un giro del disco: finche' il PC trasferisce si resta qui qualche millisecondo, altrimenti la
// pausa del ciclo principale fra un blocco e l'altro dimezzerebbe la velocita'.
constexpr std::uint32_t DiskSliceMs = 12, DiskQuietMs = 3;
void diskTask() {
    const std::uint32_t t0 = board::millis();
    std::uint32_t last = t0;
    std::uint64_t moved = disk ? disk->bytesRead() + disk->bytesWritten() : 0;
    do {
        tud_task();
        const std::uint64_t m = disk ? disk->bytesRead() + disk->bytesWritten() : 0;
        if (m != moved) { moved = m; last = board::millis(); }
    } while (board::millis() - last < DiskQuietMs && board::millis() - t0 < DiskSliceMs);
}

// ---- host
std::uint8_t cdcIndex = 0xFF;
class HostPort final : public fx::link::Port {
public:
    bool connected() override { tuh_task(); return cdcIndex != 0xFF && tuh_cdc_mounted(cdcIndex); }
    std::size_t read(std::uint8_t* buf, std::size_t max) override {
        if (!connected()) return 0;
        return tuh_cdc_read_available(cdcIndex) ? tuh_cdc_read(cdcIndex, buf, static_cast<std::uint32_t>(max)) : 0;
    }
    void write(const std::uint8_t* data, std::size_t size) override {
        const std::uint32_t t0 = board::millis();
        while (size && connected() && board::millis() - t0 < 500) {   // il protocollo ripete cio' che manca
            const std::uint32_t n = tuh_cdc_write(cdcIndex, data, static_cast<std::uint32_t>(size));
            data += n; size -= n;
            tuh_cdc_write_flush(cdcIndex);
        }
        if (cdcIndex != 0xFF) tuh_cdc_write_flush(cdcIndex);
    }
};
} // namespace

void usbService() {
    if (use == Use::Disk) diskTask();
    else if (use == Use::Host) tuh_task();
}
bool usbConfigured() { return use == Use::Serial && tud_mounted() && !tud_suspended(); }

bool diskStart() {
    if (use != Use::Serial) return false;
    fx::files::FatFsFileSystem& fs = sdFileSystem();
    fs.release();                                             // da qui la scheda e' del PC
    delete disk;
    disk = nullptr;                                           // se manca la memoria non resta il disco di prima
    disk = new fx::usbdisk::Disk(fs.device());
    if (!disk->begin()) { delete disk; disk = nullptr; return false; }
    std::printf("[usb] disco\n");
    wasMounted = stopped = false;
    goneAt = 0;
    detach();
    use = Use::Disk;
    const tusb_rhport_init_t device = {.role = TUSB_ROLE_DEVICE, .speed = TUSB_SPEED_FULL};
    if (!tusb_rhport_init(0, &device)) { diskStop(); return false; }
    diskAt = board::millis();
    return true;
}
int diskState() {
    using S = fx::app::Platform::DiskState;
    if (use != Use::Disk || !disk) return static_cast<int>(S::Off);
    if (stopped) return static_cast<int>(S::Ejected);
    const std::uint32_t now = board::millis();
    const bool here = tud_mounted() && !tud_suspended();
    if (here) { wasMounted = true; goneAt = 0; return static_cast<int>(S::Connected); }
    if (!wasMounted) return static_cast<int>(now - diskAt < MountMs ? S::Preparing : S::Unplugged);
    // Cavo staccato o PC in sospensione: senza traffico il bus sembra fermo (13-9).
    if (goneAt == 0) goneAt = now | 1u;
    return static_cast<int>(now - goneAt < GoneMs ? S::Connected : S::Unplugged);
}
void diskStop() {
    if (use != Use::Disk) return;
    if (disk) (void)disk->flush();
    detach();
    use = Use::Serial;
    stdio_usb_init();                                         // riavvia anche TinyUSB come dispositivo
    delete disk;
    disk = nullptr;
    sdFileSystem().release();                                 // la prossima operazione rilegge il volume da capo
    std::printf("[usb] seriale\n");
}

fx::link::Port* hostStart() {
    static HostPort port;
    if (use == Use::Host) return &port;
    if (use != Use::Serial) return nullptr;
    std::printf("[usb] host\n");
    detach();
    use = Use::Host;
    cdcIndex = 0xFF;
    const tusb_rhport_init_t host = {.role = TUSB_ROLE_HOST, .speed = TUSB_SPEED_FULL};
    if (!tusb_rhport_init(0, &host)) { hostStop(); return nullptr; }
    return &port;
}
void hostStop() {
    if (use != Use::Host) return;
    tuh_deinit(0);
    cdcIndex = 0xFF;
    use = Use::Serial;
    stdio_usb_init();                                         // riavvia anche TinyUSB come dispositivo
}
} // namespace board

// ---------------------------------------------------------------- richiami di TinyUSB
extern "C" {
void tuh_cdc_mount_cb(uint8_t idx) { board::cdcIndex = idx; }
void tuh_cdc_umount_cb(uint8_t idx) { if (board::cdcIndex == idx) board::cdcIndex = 0xFF; }

// Disco
void tud_msc_inquiry_cb(uint8_t, uint8_t vendor[8], uint8_t product[16], uint8_t revision[4]) {
    std::memcpy(vendor, "PicoCalc", 8);
    std::memcpy(product, "FX microSD      ", 16);
    std::memcpy(revision, "1.31", 4);
}
bool tud_msc_test_unit_ready_cb(uint8_t lun) {
    if (board::disk && board::disk->ready()) return true;
    tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3A, 0x00);  // supporto assente
    return false;
}
void tud_msc_capacity_cb(uint8_t, uint32_t* count, uint16_t* size) {
    *count = board::disk ? board::disk->blocks() : 0;
    *size = fx::usbdisk::Disk::BlockSize;
}
bool tud_msc_is_writable_cb(uint8_t) { return true; }
bool tud_msc_start_stop_cb(uint8_t, uint8_t, bool start, bool) {
    // STOP, con o senza espulsione: il PC ha scritto tutto e ha finito (13-4).
    if (!start && board::disk) { (void)board::disk->flush(); board::disk->eject(); board::stopped = true; }
    return true;
}
int32_t tud_msc_read10_cb(uint8_t, uint32_t lba, uint32_t offset, void* buffer, uint32_t size) { return board::disk ? board::disk->read(lba, offset, buffer, size) : -1; }
int32_t tud_msc_write10_cb(uint8_t, uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t size) { return board::disk ? board::disk->write(lba, offset, buffer, size) : -1; }
int32_t tud_msc_scsi_cb(uint8_t lun, uint8_t const command[16], void*, uint16_t) {
    if (command[0] == 0x35) return board::disk && board::disk->flush() ? 0 : -1;   // SYNCHRONIZE CACHE
    if (command[0] == SCSI_CMD_PREVENT_ALLOW_MEDIUM_REMOVAL) return 0;
    tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00);
    return -1;
}

// Descrittori. Uso normale: gli stessi di pico_stdio_usb (VID e PID di Raspberry Pi per la
// seriale dell'SDK, interfaccia di reset per picotool). Disco: numero di serie e versione
// diversi, cosi' il PC non riusa cio' che ricorda della seriale.
namespace {
enum : uint8_t { StrLanguage, StrManufacturer, StrProduct, StrSerial, StrCdc, StrReset, StrDisk };
constexpr uint16_t Vid = 0x2E8A, Pid = 0x0009;
constexpr int SerialConfigBytes = TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN + 9, DiskConfigBytes = TUD_CONFIG_DESC_LEN + TUD_MSC_DESC_LEN;
const tusb_desc_device_t kSerialDevice = {
    .bLength = sizeof(tusb_desc_device_t), .bDescriptorType = TUSB_DESC_DEVICE,
#if PICO_STDIO_USB_ENABLE_RESET_VIA_VENDOR_INTERFACE && PICO_STDIO_USB_RESET_INTERFACE_SUPPORT_MS_OS_20_DESCRIPTOR
    .bcdUSB = 0x0210,
#else
    .bcdUSB = 0x0200,
#endif
    .bDeviceClass = TUSB_CLASS_MISC, .bDeviceSubClass = MISC_SUBCLASS_COMMON, .bDeviceProtocol = MISC_PROTOCOL_IAD, .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = Vid, .idProduct = Pid, .bcdDevice = 0x0100, .iManufacturer = StrManufacturer, .iProduct = StrProduct, .iSerialNumber = StrSerial, .bNumConfigurations = 1};
const tusb_desc_device_t kDiskDevice = {
    .bLength = sizeof(tusb_desc_device_t), .bDescriptorType = TUSB_DESC_DEVICE, .bcdUSB = 0x0200,
    .bDeviceClass = 0, .bDeviceSubClass = 0, .bDeviceProtocol = 0, .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = Vid, .idProduct = Pid, .bcdDevice = 0x0131, .iManufacturer = StrManufacturer, .iProduct = StrDisk, .iSerialNumber = StrSerial, .bNumConfigurations = 1};
const uint8_t kSerialConfig[SerialConfigBytes] = {
    TUD_CONFIG_DESCRIPTOR(1, 3, 0, SerialConfigBytes, 0, 250),
    TUD_CDC_DESCRIPTOR(0, StrCdc, 0x81, 8, 0x02, 0x82, 64),
    9, TUSB_DESC_INTERFACE, 2, 0, 0, TUSB_CLASS_VENDOR_SPECIFIC, RESET_INTERFACE_SUBCLASS, RESET_INTERFACE_PROTOCOL, StrReset};
const uint8_t kDiskConfig[DiskConfigBytes] = {TUD_CONFIG_DESCRIPTOR(1, 1, 0, DiskConfigBytes, 0, 250), TUD_MSC_DESCRIPTOR(0, StrDisk, 0x01, 0x81, 64)};
bool asDisk() { return board::use == board::Use::Disk; }
} // namespace
uint8_t const* tud_descriptor_device_cb(void) { return reinterpret_cast<uint8_t const*>(asDisk() ? &kDiskDevice : &kSerialDevice); }
uint8_t const* tud_descriptor_configuration_cb(uint8_t) { return asDisk() ? kDiskConfig : kSerialConfig; }
uint16_t const* tud_descriptor_string_cb(uint8_t index, uint16_t) {
    static uint16_t out[32];
    static char serial[PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + 2];
    const char* s = nullptr;
    switch (index) {
    case StrLanguage: out[0] = static_cast<uint16_t>((TUSB_DESC_STRING << 8) | 4); out[1] = 0x0409; return out;
    case StrManufacturer: s = "Raspberry Pi"; break;
    case StrProduct: s = "Pico"; break;
    case StrSerial:
        pico_get_unique_board_id_string(serial, sizeof serial - 1);
        if (asDisk()) std::strcat(serial, "D");
        s = serial;
        break;
    case StrCdc: s = "Board CDC"; break;
    case StrReset: s = "Reset"; break;
    case StrDisk: s = "PicoCalc microSD"; break;
    default: return nullptr;
    }
    std::size_t n = 0;
    for (; s[n] && n < 31; ++n) out[1 + n] = static_cast<uint8_t>(s[n]);
    out[0] = static_cast<uint16_t>((TUSB_DESC_STRING << 8) | (2 * n + 2));
    return out;
}
} // extern "C"
