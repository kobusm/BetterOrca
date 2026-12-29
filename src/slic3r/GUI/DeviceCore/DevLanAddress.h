/**
 * @file DevLanAddress.h
 * @brief Picks the address a LAN printer is reached at: its local one, or a VPN one when away.
 */

#pragma once
#include <chrono>
#include <functional>
#include <string>

namespace Slic3r
{

class DevLanAddress
{
public:
    DevLanAddress() = delete;

    // The port Bambu printers take commands on (MQTT over TLS).
    static constexpr unsigned short BBL_MQTT_PORT = 8883;
    // Long enough for a second attempt when the first packet to a sleeping Wi-Fi printer is lost.
    static constexpr std::chrono::milliseconds PROBE_TIMEOUT{3000};

    // Whether something accepts connections at `port` of `address` (an IP, host name or URL, whose own
    // port is ignored, as Bambu's network plug-in does). Blocks for up to `timeout` per resolved IP.
    static bool is_reachable(const std::string& address,
                             unsigned short port = BBL_MQTT_PORT,
                             std::chrono::milliseconds timeout = PROBE_TIMEOUT);

    // Whether to connect through `vpn` rather than `local`. The local address is always tried first, and
    // is also the answer when neither can be reached, so that the error is about the local one.
    static bool should_use_vpn(const std::string& local, const std::string& vpn,
                               const std::function<bool(const std::string&)>& reachable);
};

} // namespace Slic3r
