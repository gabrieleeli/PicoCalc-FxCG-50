#pragma once
// v1.24.0 (solo Pimoroni Pico Plus 2 W): la microSD vista con PICOCALC spostata in
// un'altra cartella (eActivity `[FLASHOLD]`, la copia completa della flash fatta
// dalla migrazione della v1.23.0, ANALISI_FONTI_v1.24.0 A9). "PICOCALC" e
// "PICOCALC/..." diventano `root` e `root/...`; gli altri percorsi restano come
// sono. Spostato da flash_migration.cpp (v1.23.0, D10), il comportamento e' lo stesso.
#include "file_store.hpp"
#include <memory>
#include <string>

namespace fx::oldflash {
std::unique_ptr<files::FileSystem> makeRooted(files::FileSystem& sd, const std::string& root);
} // namespace fx::oldflash
