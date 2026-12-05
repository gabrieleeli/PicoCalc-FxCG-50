# PicoCalc FX-CG50 AI — board selection and flash layout.
#
# This file MUST be included before the Pico SDK import: the SDK derives the
# platform (rp2350-arm-s), the board header and PICO_FLASH_SIZE_BYTES from
# PICO_BOARD while pico_sdk_import.cmake / pico_sdk_init() run.
#
#   FXAI_BOARD=PICO_PLUS_2W  -> PICO_BOARD=pimoroni_pico_plus2_w_rp2350 (default, main target)
#   FXAI_BOARD=PICO2W        -> PICO_BOARD=pico2_w                       (alternative profile)
#
# Use one build directory per board (scripts/build.sh does this): switching
# FXAI_BOARD inside an existing build directory is rejected because the SDK
# caches platform/toolchain decisions derived from the first board.

set(_fxai_known_boards PICO_PLUS_2W PICO2W)

# `cmake -DPICO_BOARD=pico2_w` (v1.8.0 build instructions) or
# `-DPICO_BOARD=pimoroni_pico_plus2_w_rp2350` without FXAI_BOARD selects the
# matching FXAI board on the first configure.
set(_fxai_default_board PICO_PLUS_2W)
if(NOT DEFINED CACHE{FXAI_BOARD} AND NOT DEFINED FXAI_BOARD AND DEFINED PICO_BOARD)
    if(PICO_BOARD STREQUAL "pico2_w")
        set(_fxai_default_board PICO2W)
    elseif(PICO_BOARD STREQUAL "pimoroni_pico_plus2_w_rp2350")
        set(_fxai_default_board PICO_PLUS_2W)
    else()
        message(FATAL_ERROR "PICO_BOARD=${PICO_BOARD} is not supported by this firmware. "
                            "Use -DFXAI_BOARD=PICO_PLUS_2W or -DFXAI_BOARD=PICO2W.")
    endif()
endif()

# The cache default carries the inferred board (a plain variable would be
# shadowed by set(CACHE) under policy CMP0126 OLD).
set(FXAI_BOARD "${_fxai_default_board}" CACHE STRING "Target board: PICO_PLUS_2W (Pimoroni Pico Plus 2 W) or PICO2W (Raspberry Pi Pico 2 W)")
set_property(CACHE FXAI_BOARD PROPERTY STRINGS ${_fxai_known_boards})
string(TOUPPER "${FXAI_BOARD}" _fxai_board_upper)
string(REPLACE "-" "_" _fxai_board_upper "${_fxai_board_upper}")
if(_fxai_board_upper STREQUAL "PICO2_W" OR _fxai_board_upper STREQUAL "PICO_2W")
    set(_fxai_board_upper PICO2W)
endif()
if(_fxai_board_upper STREQUAL "PICOPLUS2W" OR _fxai_board_upper STREQUAL "PICO_PLUS2_W")
    set(_fxai_board_upper PICO_PLUS_2W)
endif()

if(_fxai_board_upper STREQUAL "PICO2W")
    set(_fxai_pico_board pico2_w)
    set(FXAI_BOARD_SUFFIX pico2w)
    set(FXAI_BOARD_DISPLAY_NAME "Raspberry Pi Pico 2 W")
    set(FXAI_HAS_PSRAM 0)
    set(FXAI_FLASH_SIZE_BYTES 4194304)           # 4 MiB (pico2_w.h)
    set(_fxai_default_fw_partition 2097152)       # 2 MiB firmware partition
    set(_fxai_record_size 131072)                 # 2 x 64 KiB, v1.8.0 location (last 128 KiB)
    set(_fxai_record_tail_guard 0)                # saves are capped instead (see storage.hpp)
    set(_fxai_fw_margin 32768)                    # v1.15.0: 32 KiB kept free for future fixes (image <= 2 064 384 B)
elseif(_fxai_board_upper STREQUAL "PICO_PLUS_2W")
    set(_fxai_pico_board pimoroni_pico_plus2_w_rp2350)
    set(FXAI_BOARD_SUFFIX pico_plus_2w)
    set(FXAI_BOARD_DISPLAY_NAME "Pimoroni Pico Plus 2 W")
    set(FXAI_HAS_PSRAM 1)
    set(FXAI_FLASH_SIZE_BYTES 16777216)          # 16 MiB (pimoroni_pico_plus2_w_rp2350.h)
    # v1.23.0: the firmware partition runs up to the diagnostic sector, right
    # before BTstack (computed below from the record store: 0xEFC000); the user
    # files live on the microSD, the LittleFS of v1.9.0-v1.22.1 is gone.
    set(_fxai_default_fw_partition 0)
    set(_fxai_record_size 1048576)                # 2 x 512 KiB
    set(_fxai_record_tail_guard 4096)             # last sector never written (RP2350-E10)
    set(_fxai_fw_margin 0)                        # v1.23.0: 10 % of the new partition, computed below
else()
    message(FATAL_ERROR "Unknown FXAI_BOARD='${FXAI_BOARD}'. Valid values: ${_fxai_known_boards}")
endif()
set(FXAI_BOARD "${_fxai_board_upper}" CACHE STRING "Target board" FORCE)

if(DEFINED CACHE{FXAI_CONFIGURED_BOARD} AND NOT FXAI_CONFIGURED_BOARD STREQUAL FXAI_BOARD)
    message(FATAL_ERROR "This build directory was configured for ${FXAI_CONFIGURED_BOARD}; "
                        "FXAI_BOARD=${FXAI_BOARD} needs a separate build directory "
                        "(e.g. ./scripts/build.sh --board ${FXAI_BOARD_SUFFIX}).")
endif()
if(NOT DEFINED CACHE{FXAI_CONFIGURED_BOARD} AND DEFINED PICO_BOARD AND NOT PICO_BOARD STREQUAL _fxai_pico_board)
    message(FATAL_ERROR "PICO_BOARD=${PICO_BOARD} contradicts FXAI_BOARD=${FXAI_BOARD} "
                        "(which requires PICO_BOARD=${_fxai_pico_board}). Pass only -DFXAI_BOARD.")
endif()
set(FXAI_CONFIGURED_BOARD "${FXAI_BOARD}" CACHE INTERNAL "Board this build directory was configured for")
set(PICO_BOARD "${_fxai_pico_board}" CACHE STRING "Pico SDK board (derived from FXAI_BOARD)" FORCE)

# ---------------------------------------------------------------------------
# Feature flags (every flag can be overridden).
option(FXAI_ENABLE_BT  "Bluetooth LE through pico_btstack (no feature needs it; never required to build)" OFF)
option(FXAI_FRAMEBUFFER_IN_PSRAM "Place the 320x320 RGB565 framebuffer in PSRAM (default: SRAM, see docs/PICO_PLUS_2W.md)" OFF)
option(FXAI_ENABLE_LTO "Link-time optimisation of the application sources (experimental)" OFF)

# -O2 by default on both boards: code runs from flash through the 16 KiB XIP
# cache (shared with the PSRAM on the Pico Plus 2 W), so smaller code than the
# SDK's -O3 Release default keeps more of it cached. -O3 and -Os remain available.
set(FXAI_OPT_LEVEL "O2" CACHE STRING "Firmware optimisation level: O2, O3 or Os")
set_property(CACHE FXAI_OPT_LEVEL PROPERTY STRINGS O2 O3 Os)
if(NOT FXAI_OPT_LEVEL MATCHES "^(O2|O3|Os)$")
    message(FATAL_ERROR "FXAI_OPT_LEVEL must be O2, O3 or Os (got '${FXAI_OPT_LEVEL}')")
endif()

# Allocations at least this large go to PSRAM first (PREFER_PSRAM); smaller
# ones prefer SRAM. Ignored on boards without PSRAM.
set(FXAI_PSRAM_NEW_THRESHOLD 512 CACHE STRING "operator new size threshold (bytes) for PSRAM placement")

if(FXAI_FRAMEBUFFER_IN_PSRAM AND NOT FXAI_HAS_PSRAM)
    message(WARNING "FXAI_FRAMEBUFFER_IN_PSRAM ignored: ${FXAI_BOARD_DISPLAY_NAME} has no PSRAM")
    set(FXAI_FRAMEBUFFER_IN_PSRAM OFF CACHE BOOL "" FORCE)
endif()

# ---------------------------------------------------------------------------
# Flash layout (computed from the board flash size, mirrored by board_config.hpp):
#   [0, FW)               firmware image (size-checked after every build)
#   [FW, FW+4K)           diagnostic sector (flash/PSRAM interaction test)
#   [FW+4K, BT)           LittleFS internal file system (Pico 2 W only)
#   Pico Plus 2 W (v1.23.0): [0, DIAG) firmware, [DIAG, BT) diagnostic sector,
#                         no file system (user files on the microSD); the
#                         LittleFS of v1.22.1 is still read at 0x401000.
#   [BT, BT+8K)           BTstack storage (kept even with Bluetooth off, so
#                         toggling FXAI_ENABLE_BT never moves the file system)
#   [REC, REC+RECSIZE)    workspace record store (A/B slots)
#   last 4 KiB            never written: the RP2350-E10 UF2 workaround overwrites
#                         the last flash block (pico-sdk PR #2412). On the Pico 2 W
#                         the record keeps the v1.8.0 location and saves are capped.
set(FXAI_FLASH_RECORD_SIZE ${_fxai_record_size})
math(EXPR FXAI_FLASH_RECORD_OFFSET "${FXAI_FLASH_SIZE_BYTES} - ${_fxai_record_tail_guard} - ${FXAI_FLASH_RECORD_SIZE}")
math(EXPR FXAI_FLASH_BT_OFFSET     "${FXAI_FLASH_RECORD_OFFSET} - 8192")
if(FXAI_BOARD STREQUAL "PICO_PLUS_2W")
    # v1.23.0 (Pimoroni Pico Plus 2 W): firmware [0, DIAG), diagnostic sector
    # [DIAG, BT), BTstack, record store and last sector where they were. The
    # partition is derived from the map (an old cache value of 4 MiB would
    # describe the v1.22.1 layout): FORCE. Budget: 90 % of the partition.
    math(EXPR FXAI_FLASH_DIAG_OFFSET "${FXAI_FLASH_BT_OFFSET} - 4096")
    set(FXAI_FIRMWARE_PARTITION_BYTES ${FXAI_FLASH_DIAG_OFFSET} CACHE STRING "Firmware partition size in bytes" FORCE)
    math(EXPR _fxai_fw_margin "(${FXAI_FIRMWARE_PARTITION_BYTES} + 9) / 10")
    set(FXAI_FIRMWARE_MARGIN_BYTES ${_fxai_fw_margin} CACHE STRING "Firmware partition bytes that must stay free" FORCE)
    # v1.24.0: no image ceilings any more (the migrations of v1.23.0 are gone):
    # the image may grow up to the 90 % budget. The superblock of the LittleFS
    # of v1.9.0-v1.22.1 (0x401000) and the v1.8.0 workspace record (0x3E0000)
    # are only read, to warn whoever skipped v1.23.0 (src/old_flash.cpp), and
    # only while the image stays below them: an informational line says how
    # many bytes are left (cmake/check_firmware_size.cmake, FXAI_NOTES).
    set(FXAI_LEGACY_FS_OFFSET 4198400)            # 0x401000
    math(EXPR FXAI_LEGACY_FS_SIZE "${FXAI_FLASH_BT_OFFSET} - ${FXAI_LEGACY_FS_OFFSET}")   # 11 517 952 B
    set(FXAI_LEGACY_V180_RECORD_OFFSET 4063232)   # 0x3E0000
    set(FXAI_IMAGE_NOTES "${FXAI_LEGACY_V180_RECORD_OFFSET}:read-only check of the v1.8.0 record (old_flash.hpp)|${FXAI_LEGACY_FS_OFFSET}:read-only check of the v1.22.1 LittleFS superblock (old_flash.hpp)")
    math(EXPR _fxai_fw_rem "${FXAI_FIRMWARE_PARTITION_BYTES} % 4096")
    if(NOT _fxai_fw_rem EQUAL 0 OR FXAI_LEGACY_FS_SIZE LESS 65536)
        message(FATAL_ERROR "Pico Plus 2 W flash layout: partition ${FXAI_FIRMWARE_PARTITION_BYTES} B is not made of sectors")
    endif()
else()
    set(FXAI_FIRMWARE_PARTITION_BYTES ${_fxai_default_fw_partition} CACHE STRING "Firmware partition size in bytes")
    math(EXPR _fxai_fw_rem "${FXAI_FIRMWARE_PARTITION_BYTES} % 4096")
    if(NOT _fxai_fw_rem EQUAL 0)
        message(FATAL_ERROR "FXAI_FIRMWARE_PARTITION_BYTES must be a multiple of 4096")
    endif()
    # v1.15.0: bytes of the firmware partition that the image must leave free
    # (checked as an error after every build, cmake/check_firmware_size.cmake).
    set(FXAI_FIRMWARE_MARGIN_BYTES ${_fxai_fw_margin} CACHE STRING "Firmware partition bytes that must stay free")
    math(EXPR FXAI_FLASH_DIAG_OFFSET   "${FXAI_FIRMWARE_PARTITION_BYTES}")
    math(EXPR FXAI_FLASH_FS_OFFSET     "${FXAI_FIRMWARE_PARTITION_BYTES} + 4096")
    math(EXPR FXAI_FLASH_FS_SIZE       "${FXAI_FLASH_BT_OFFSET} - ${FXAI_FLASH_FS_OFFSET}")
    set(FXAI_IMAGE_NOTES "")
    if(FXAI_FLASH_FS_SIZE LESS 65536)
        message(FATAL_ERROR "Flash layout leaves only ${FXAI_FLASH_FS_SIZE} bytes for LittleFS")
    endif()
endif()

file(READ "${CMAKE_CURRENT_LIST_DIR}/../VERSION" FXAI_VERSION)
string(STRIP "${FXAI_VERSION}" FXAI_VERSION)

if(FXAI_BOARD STREQUAL "PICO_PLUS_2W")
    set(_fxai_fs_text "user files on the microSD, superblock of the old LittleFS @ ${FXAI_LEGACY_FS_OFFSET} only read (no ceilings)")
else()
    set(_fxai_fs_text "LittleFS=${FXAI_FLASH_FS_SIZE} B @ ${FXAI_FLASH_FS_OFFSET}")
endif()
message(STATUS "PicoCalc FX AI ${FXAI_VERSION}: FXAI_BOARD=${FXAI_BOARD} -> PICO_BOARD=${PICO_BOARD}, "
               "PSRAM=${FXAI_HAS_PSRAM}, flash=${FXAI_FLASH_SIZE_BYTES} B, "
               "firmware partition=${FXAI_FIRMWARE_PARTITION_BYTES} B, ${_fxai_fs_text}, "
               "record store=${FXAI_FLASH_RECORD_SIZE} B @ ${FXAI_FLASH_RECORD_OFFSET}")
message(STATUS "Features: BT=${FXAI_ENABLE_BT} FB_IN_PSRAM=${FXAI_FRAMEBUFFER_IN_PSRAM} "
               "OPT=-${FXAI_OPT_LEVEL} LTO=${FXAI_ENABLE_LTO}")

# Compile definitions shared by the firmware target.
function(fxai_apply_board_definitions target)
    if(FXAI_BOARD STREQUAL "PICO2W")
        set(_board_def FXAI_BOARD_PICO2W=1)
    else()
        set(_board_def FXAI_BOARD_PICO_PLUS_2W=1)
    endif()
    foreach(flag FXAI_ENABLE_BT FXAI_FRAMEBUFFER_IN_PSRAM)
        if(${flag})
            list(APPEND _flag_defs ${flag}=1)
        else()
            list(APPEND _flag_defs ${flag}=0)
        endif()
    endforeach()
    if(FXAI_BOARD STREQUAL "PICO2W")
        set(_fs_defs FXAI_FLASH_FS_OFFSET=${FXAI_FLASH_FS_OFFSET} FXAI_FLASH_FS_SIZE=${FXAI_FLASH_FS_SIZE})
    else()
        # v1.23.0: no LittleFS partition on the Pico Plus 2 W; v1.24.0: only the
        # superblock of the old one is read (old_flash.hpp).
        set(_fs_defs FXAI_LEGACY_FS_OFFSET=${FXAI_LEGACY_FS_OFFSET} FXAI_LEGACY_FS_SIZE=${FXAI_LEGACY_FS_SIZE})
    endif()
    target_compile_definitions(${target} PRIVATE
        ${_board_def}
        ${_flag_defs}
        FXAI_BOARD_NAME="${FXAI_BOARD_DISPLAY_NAME}"
        FXAI_BOARD_ID="${FXAI_BOARD_SUFFIX}"
        FXAI_HAS_PSRAM=${FXAI_HAS_PSRAM}
        FXAI_FLASH_SIZE=${FXAI_FLASH_SIZE_BYTES}
        FXAI_FIRMWARE_PARTITION_BYTES=${FXAI_FIRMWARE_PARTITION_BYTES}
        FXAI_FLASH_DIAG_OFFSET=${FXAI_FLASH_DIAG_OFFSET}
        ${_fs_defs}
        FXAI_FLASH_BT_OFFSET=${FXAI_FLASH_BT_OFFSET}
        FXAI_FLASH_RECORD_OFFSET=${FXAI_FLASH_RECORD_OFFSET}
        FXAI_FLASH_RECORD_SIZE=${FXAI_FLASH_RECORD_SIZE}
        FXAI_PSRAM_NEW_THRESHOLD=${FXAI_PSRAM_NEW_THRESHOLD}
    )
    if(FXAI_ENABLE_BT)
        # BTstack keeps its pairing data in the reserved area, never in the last sector.
        target_compile_definitions(${target} PRIVATE PICO_FLASH_BANK_STORAGE_OFFSET=${FXAI_FLASH_BT_OFFSET})
    endif()
endfunction()
