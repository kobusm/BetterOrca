// Compiled into every test program on macOS.
//
// macOS builds these programs as app bundles, so it can open them like an app: from Finder, a launcher, or
// the Reopen button of the message it shows when a test crashes. They then get no arguments, which for Catch2
// means running every test, with windows and error messages popping up on the user's screen. So quit instead.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

__attribute__((constructor)) static void refuse_app_launch(int argc, char**)
{
    // Set by launchd to application.<app ID>.<numbers> for an app it opens. Programs started from that app
    // inherit it, as from a terminal, so the ID has to be this program's own. That ends in the program's name.
    const char* service = std::getenv("XPC_SERVICE_NAME");
    if (argc > 1 || !service)
        return;
    const std::string name = service;
    if (name.rfind("application.", 0) == 0 && name.find(std::string(".dev.") + getprogname() + ".") != std::string::npos) {
        std::fprintf(stderr, "%s holds tests: run it from a terminal or with ctest.\n", getprogname());
        _exit(0);
    }
}
