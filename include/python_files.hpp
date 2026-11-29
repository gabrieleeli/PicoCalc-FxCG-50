#pragma once
// v1.22.0 — i file per import della modalita' Python sulla SD (solo Pimoroni Pico Plus 2 W).
//
// Fornitore py::Files della modalita' (e dei test): i percorsi sono quelli di sys.path,
//  * ""            la cartella dello script (PICOCALC/CODE/PY/...): "util.py", "pac/__init__.py";
//  * "/lib/<nome>" la radice della libreria <nome> installata in PICOCALC/LIB/PY;
//  * "/builtin"    i moduli scritti in Python nella flash (li serve la sessione, non questo).
// I nomi si confrontano CON le maiuscole come fa CPython anche su FAT, che non le distingue:
// "import frazioni" non trova Frazioni.py (cosi' uno script Frazioni.py che importa la
// libreria frazioni non importa se stesso). Gli elenchi delle cartelle si leggono una volta
// per esecuzione (set() li dimentica): durante RUN o la SHELL i file non cambiano.
#include "file_store.hpp"
#include "python_port.hpp"
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace fx::py {

class SdFiles final : public Files {
public:
    // folder: la cartella dello script; libs: (nome, radice) delle librerie da offrire.
    void set(files::FileSystem* fs, std::string folder, std::vector<std::pair<std::string, std::string>> libs);
    // Come set() con le librerie Python installate e con il manifest valido (libs::listInstalled).
    void setInstalled(files::FileSystem* fs, std::string folder);
    // "" , "/lib/<nome>" per ogni libreria (in ordine di nome), "/builtin".
    std::vector<std::string> sysPath() const;
    const std::vector<std::pair<std::string, std::string>>& libraries() const noexcept { return libs_; }
    Kind stat(const std::string& path) override;
    bool read(const std::string& path, std::string& out) override;

private:
    // Il percorso vero sulla SD con i nomi scritti esattamente cosi'; false se non c'e'.
    bool resolve(const std::string& path, std::string& real, Kind& kind);
    const std::vector<files::Entry>* listing(const std::string& dir);
    files::FileSystem* fs_{nullptr};
    std::string folder_;
    std::vector<std::pair<std::string, std::string>> libs_;
    std::map<std::string, std::vector<files::Entry>> dirs_;
};

} // namespace fx::py
