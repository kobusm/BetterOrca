#import "SleepWatcherMac.h"

#import <AppKit/AppKit.h>

#include <utility>

namespace Slic3r { namespace GUI {

void watch_system_sleep(std::function<void()> will_sleep, std::function<void()> did_wake)
{
    // Sleep and wake are only posted to the workspace's own centre. A nil queue runs the block before the
    // post returns, so that the work is done by the time the Mac sleeps.
    NSNotificationCenter* center = [[NSWorkspace sharedWorkspace] notificationCenter];
    const auto observe = [center](NSNotificationName name, std::function<void()> fn) {
        [center addObserverForName:name object:nil queue:nil usingBlock:^(NSNotification*) { fn(); }];
    };
    observe(NSWorkspaceWillSleepNotification, std::move(will_sleep));
    observe(NSWorkspaceDidWakeNotification, std::move(did_wake));
}

}} // namespace Slic3r::GUI
