#pragma once
// Pequenas funcoes do sistema que mudam de nome entre Linux, macOS e Windows.
#include <cstdlib>
#include <filesystem>
#include <string>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace platform {

inline long processId() {
#ifdef _WIN32
    return static_cast<long>(::_getpid());
#else
    return static_cast<long>(::getpid());
#endif
}

inline void unsetEnvironment(const char* name) {
#ifdef _WIN32
    ::_putenv_s(name, "");   // No Windows, valor vazio remove a variavel.
#else
    ::unsetenv(name);
#endif
}

// O SDL devolve caminhos em UTF-8. No Windows, std::filesystem le std::string na pagina de codigo local,
// entao uma pasta como "Documentos/Gravações" viraria lixo sem a conversao explicita.
inline std::filesystem::path pathFromUtf8(const std::string& text) {
#ifdef _WIN32
    return std::filesystem::u8path(text);
#else
    return std::filesystem::path(text);
#endif
}

} // namespace platform
