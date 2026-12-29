#include "DevLanSearch.h"

#include <algorithm>
#include <array>
#include <sstream>
#include <tuple>

#include <boost/algorithm/string/case_conv.hpp>
#include <boost/algorithm/string/predicate.hpp>
#include <boost/algorithm/string/trim.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/multicast.hpp>
#include <boost/asio/ip/udp.hpp>
#include <boost/log/trivial.hpp>

#include "slic3r/GUI/DeviceCore/DevConfigUtil.h"
#include "slic3r/GUI/DeviceManager.hpp"
#include "slic3r/Utils/NetworkAgentFactory.hpp"

namespace Slic3r
{

std::vector<BBLocalMachine> DevLanSearch::found_since(const std::map<std::string, MachineObject*>& machines,
                                                      time_t since)
{
    std::vector<BBLocalMachine> found;
    for (const auto& [dev_id, obj] : machines) {
        if (!obj || obj->printer_agent_id != BBL_PRINTER_AGENT_ID || obj->last_alive < since || obj->get_dev_ip().empty())
            continue;
        BBLocalMachine printer;
        printer.dev_id       = dev_id;
        printer.dev_name     = obj->get_dev_name();
        printer.dev_ip       = obj->get_dev_ip();
        printer.printer_type = obj->printer_type;
        found.push_back(std::move(printer));
    }
    return found;
}

std::optional<BBLocalMachine> DevLanSearch::parse_announcement(const std::string& message)
{
    std::istringstream lines(message);
    std::string        line;
    if (!std::getline(lines, line) || !boost::starts_with(line, "NOTIFY "))
        return std::nullopt;

    // Anything on the network can send these, so no more is kept than a printer would send.
    constexpr size_t MAX_VALUE = 128;
    BBLocalMachine   printer;
    bool             is_printer = false;
    while (std::getline(lines, line)) {
        const size_t colon = line.find(':');
        if (colon == std::string::npos)
            continue;
        const std::string key   = boost::to_lower_copy(line.substr(0, colon));
        const std::string value = boost::trim_copy(line.substr(colon + 1));
        if (value.size() > MAX_VALUE)
            continue;
        if (key == "nt")
            is_printer = boost::starts_with(value, "urn:bambulab-com:device:3dprinter");
        else if (key == "location")
            printer.dev_ip = value;
        else if (key == "usn")
            printer.dev_id = value;
        else if (key == "devname.bambu.com")
            printer.dev_name = value;
        else if (key == "devmodel.bambu.com")
            printer.printer_type = value;
    }
    boost::system::error_code ec;
    boost::asio::ip::make_address(printer.dev_ip, ec);
    if (!is_printer || printer.dev_id.empty() || ec)
        return std::nullopt;
    printer.printer_type = _parse_printer_type(printer.printer_type);
    return printer;
}

std::vector<BBLocalMachine> DevLanSearch::merge(const std::vector<BBLocalMachine>& found, const std::vector<BBLocalMachine>& heard,
                                                const std::string& only_dev_id)
{
    std::map<std::string, BBLocalMachine> by_id;
    for (const auto* list : {&found, &heard})
        for (const BBLocalMachine& printer : *list)
            if (only_dev_id.empty() || printer.dev_id == only_dev_id)
                by_id[printer.dev_id] = printer;

    std::vector<BBLocalMachine> result;
    for (auto& [dev_id, printer] : by_id)
        result.push_back(std::move(printer));
    std::sort(result.begin(), result.end(), [](const BBLocalMachine& a, const BBLocalMachine& b) {
        // Shorter first puts 192.168.1.9 before 192.168.1.10.
        return std::make_tuple(a.dev_ip.size(), a.dev_ip, a.dev_id) < std::make_tuple(b.dev_ip.size(), b.dev_ip, b.dev_id);
    });
    return result;
}

std::vector<BBLocalMachine> DevLanSearch::choices(const std::optional<BBLocalMachine>& saved,
                                                  const std::vector<BBLocalMachine>& found)
{
    std::vector<BBLocalMachine> result;
    const bool has_saved = saved && !saved->dev_ip.empty();
    if (has_saved)
        result.push_back(*saved);
    for (const BBLocalMachine& printer : found)
        if (!has_saved || printer.dev_id != saved->dev_id || printer.dev_ip != saved->dev_ip)
            result.push_back(printer);
    return result;
}

BBLocalMachine DevLanSearch::details_for(const BBLocalMachine& chosen, const BBLocalMachine& entered,
                                         const std::optional<BBLocalMachine>& known)
{
    BBLocalMachine details;
    if (entered.dev_id.empty() || entered.dev_id == chosen.dev_id)
        details = entered;
    details.dev_id       = chosen.dev_id;
    details.dev_name     = chosen.dev_name;
    details.dev_ip       = chosen.dev_ip;
    details.printer_type = chosen.printer_type;
    if (known) {
        if (details.access_code.empty())
            details.access_code = known->access_code;
        if (details.vpn_ip.empty())
            details.vpn_ip = known->vpn_ip;
        if (details.ca_file.empty())
            details.ca_file = known->ca_file;
    }
    return details;
}

struct DevLanListener::Sockets
{
    boost::asio::io_context                   ioc;
    std::vector<boost::asio::ip::udp::socket> sockets;
};

DevLanListener::DevLanListener(const std::vector<unsigned short>& ports) : m_sockets(std::make_unique<Sockets>())
{
    using boost::asio::ip::udp;
    for (const unsigned short port : ports) {
        boost::system::error_code ec;
        udp::socket               socket(m_sockets->ioc);
        socket.open(udp::v4(), ec);
        if (!ec)
            socket.set_option(udp::socket::reuse_address(true), ec);
#ifdef SO_REUSEPORT
        // macOS needs this one to share a port, and then gives every listener its own copy of a broadcast.
        if (!ec)
            socket.set_option(boost::asio::detail::socket_option::boolean<SOL_SOCKET, SO_REUSEPORT>(true), ec);
#endif
        if (!ec)
            socket.bind(udp::endpoint(udp::v4(), port), ec);
        if (!ec)
            socket.non_blocking(true, ec);
        if (ec) {
            BOOST_LOG_TRIVIAL(warning) << "Can't listen for printers on port " << port << ": " << ec.message();
            continue;
        }
        // Printers broadcast; the group is for networks that only pass on multicasts.
        boost::system::error_code ignored;
        socket.set_option(boost::asio::ip::multicast::join_group(boost::asio::ip::make_address_v4("239.255.255.250")), ignored);
        m_sockets->sockets.push_back(std::move(socket));
    }
}

DevLanListener::~DevLanListener() = default;

std::vector<BBLocalMachine> DevLanListener::receive()
{
    constexpr int               MAX_MESSAGES = 200; // per port and call, so that a flood can't hold up the caller
    std::vector<BBLocalMachine> heard;
    std::array<char, 4096>      buffer;
    for (auto& socket : m_sockets->sockets)
        for (int i = 0; i < MAX_MESSAGES; ++i) {
            boost::asio::ip::udp::endpoint sender;
            boost::system::error_code      ec;
            const size_t size = socket.receive_from(boost::asio::buffer(buffer), sender, 0, ec);
            if (ec)
                break; // nothing more to read
            if (auto printer = DevLanSearch::parse_announcement(std::string(buffer.data(), size)))
                heard.push_back(std::move(*printer));
        }
    return heard;
}

} // namespace Slic3r
