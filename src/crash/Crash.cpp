#include "Crash.hpp"
#include "core/Diag.hpp"
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace hudium::crash {
namespace {
thread_local const char* step = nullptr;
int fd = -1;
constexpr int kSignals[] = {SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE};
struct sigaction previousAction[5];

// Only async-signal-safe calls in here.
void put(const char* s) {
    size_t n = 0;
    while (s[n]) ++n;
    if (fd >= 0) (void)!::write(fd, s, n);
}

void handler(int signal, siginfo_t* info, void* context) {
    int index = 0;
    while (index < 4 && kSignals[index] != signal) ++index;
    char number[3] = {static_cast<char>('0' + signal / 10), static_cast<char>('0' + signal % 10), 0};
    put("====crash signal ");
    put(number);
    if (step) { put(" in HUDium: "); put(step); }
    else put(" outside a HUDium step");
    put("\n");

    const struct sigaction& old = previousAction[index];
    if (old.sa_flags & SA_SIGINFO) old.sa_sigaction(signal, info, context);
    else if (old.sa_handler != SIG_DFL && old.sa_handler != SIG_IGN) old.sa_handler(signal);
    else {
        sigaction(signal, &old, nullptr);
        raise(signal);
    }
}
}

void install(const std::filesystem::path& configDir) {
    static bool installed = false;
    if (installed) return;
    installed = true;
    std::error_code ec;
    std::filesystem::create_directories(configDir, ec);
    fd = ::open((configDir / "hudium.log").c_str(), O_WRONLY | O_APPEND | O_CREAT, 0644);
    struct sigaction action {};
    action.sa_sigaction = handler;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&action.sa_mask);
    for (int i = 0; i < 5; ++i) sigaction(kSignals[i], &action, &previousAction[i]);
}

void report(const char* where, const char* why) {
    hudium::diag::log("====crash %s: %s", where, why);
}

Scope::Scope(const char* s) : previous(step) { step = s; }
Scope::~Scope() { step = previous; }
}
