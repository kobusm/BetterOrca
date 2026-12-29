#include "DevLanAddress.h"

#include "slic3r/Utils/AsioUtils.hpp"
#include "slic3r/Utils/Http.hpp"

#include <boost/asio/ip/tcp.hpp>
#include <boost/log/trivial.hpp>

#include <atomic>

namespace Slic3r
{

bool DevLanAddress::is_reachable(const std::string& address, unsigned short port, std::chrono::milliseconds timeout)
{
    std::string host = Http::get_host_from_url(address);
    if (host.size() > 2 && host.front() == '[' && host.back() == ']') // IPv6, as URLs write it
        host = host.substr(1, host.size() - 2);
    if (host.empty())
        return false;

    try {
        boost::asio::io_context        ioc;
        boost::asio::ip::tcp::resolver resolver(ioc);
        boost::system::error_code      ec;
        const auto endpoints = resolver.resolve(host, std::to_string(port), ec);
        if (ec)
            return false;
        boost::beast::tcp_stream stream(ioc);
        const std::atomic<bool>  never_stop{false};
        return !connect_until_done(ioc, stream, endpoints, timeout, never_stop);
    } catch (const std::exception& e) {
        BOOST_LOG_TRIVIAL(warning) << "Checking a printer address failed: " << e.what();
        return false;
    }
}

bool DevLanAddress::should_use_vpn(const std::string& local, const std::string& vpn,
                                   const std::function<bool(const std::string&)>& reachable)
{
    if (vpn.empty())
        return false;
    if (local.empty())
        return true;
    return !reachable(local) && reachable(vpn);
}

} // namespace Slic3r
