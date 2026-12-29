/**
 * @file DevLanSearch.h
 * @brief What the connect dialog offers after searching for printers on the local network.
 */

#pragma once
#include <ctime>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "libslic3r/AppConfig.hpp"

namespace Slic3r
{

class MachineObject;

class DevLanSearch
{
public:
    DevLanSearch() = delete;

    // A printer announces itself about every 5 s, in turn on two ports, and some announcements get lost.
    static constexpr int SEARCH_SECONDS = 15;

    // The Bambu printers among `machines` that the network plug-in has heard since `since`.
    static std::vector<BBLocalMachine> found_since(const std::map<std::string, MachineObject*>& machines, time_t since);

    // The printer that a Bambu announcement (an SSDP NOTIFY) is about; nullopt for any other message.
    static std::optional<BBLocalMachine> parse_announcement(const std::string& message);

    // Both lists as one, ordered by address, with each printer once; `heard` has the newer details.
    // Only the printer with serial number `only_dev_id` if that is not empty.
    static std::vector<BBLocalMachine> merge(const std::vector<BBLocalMachine>& found, const std::vector<BBLocalMachine>& heard,
                                             const std::string& only_dev_id = {});

    // The addresses to choose from: the saved one first, then the found ones that differ from it.
    static std::vector<BBLocalMachine> choices(const std::optional<BBLocalMachine>& saved,
                                               const std::vector<BBLocalMachine>& found);

    // The details to show once `chosen` is picked. What was `entered` is kept unless it belongs to another
    // printer; what is still missing comes from `known`, the details stored for the chosen printer.
    static BBLocalMachine details_for(const BBLocalMachine& chosen, const BBLocalMachine& entered,
                                      const std::optional<BBLocalMachine>& known);
};

// Listens for the announcements of Bambu printers while it exists. The network plug-in listens too, but
// hears nothing when another program, such as a print farm client, was first to open the port. This one
// shares the ports.
class DevLanListener
{
public:
    explicit DevLanListener(const std::vector<unsigned short>& ports = {1990, 2021});
    ~DevLanListener();

    // The printers heard since the last call. Does not block.
    std::vector<BBLocalMachine> receive();

private:
    struct Sockets;
    std::unique_ptr<Sockets> m_sockets;
};

} // namespace Slic3r
