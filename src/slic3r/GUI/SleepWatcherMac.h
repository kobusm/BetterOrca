#pragma once

#include <functional>

namespace Slic3r { namespace GUI {

// Calls will_sleep right before the Mac goes to sleep, which waits for it to return, and did_wake when the
// user wakes the Mac (not for the brief wakes macOS makes by itself meanwhile). Both on the main thread,
// until the app exits. To be called once.
void watch_system_sleep(std::function<void()> will_sleep, std::function<void()> did_wake);

}} // namespace Slic3r::GUI
