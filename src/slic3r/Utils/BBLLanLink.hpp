#ifndef __BBL_LAN_LINK_HPP__
#define __BBL_LAN_LINK_HPP__

#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

namespace Slic3r {

/**
 * Keeps Bambu's network plug-in from being told to disconnect while its LAN connection is down.
 *
 * When a LAN connection drops, the plug-in reports it lost and keeps reconnecting by itself. A disconnect
 * in that state, or a connect, which starts with one, frees the listener of the connection but leaves the
 * reconnecting running, so the app crashes once the printer answers again, be it hours later. Here such a
 * disconnect waits for the plug-in to reconnect, when it is safe.
 *
 * connect() and disconnect() are for the main thread; on_result() may come from any thread.
 */
class BBLLanLink : public std::enable_shared_from_this<BBLLanLink>
{
public:
    struct Target
    {
        std::string dev_id, host, username, password;
        bool        use_ssl = true;
        bool operator==(const Target& o) const
        {
            return dev_id == o.dev_id && host == o.host && username == o.username && password == o.password && use_ssl == o.use_ssl;
        }
    };
    using ResultFn = std::function<void(int state, std::string dev_id, std::string msg)>;
    struct Hooks
    {
        std::function<int(const Target&)> connect;    // the plug-in's own calls
        std::function<int()>              disconnect;
        // Runs fn on the main thread after delay. Never runs it before returning: the plug-in waits for
        // its own threads in a disconnect, so one from its callback would hang.
        std::function<void(std::chrono::milliseconds delay, std::function<void()> fn)> post;
    };

    // The plug-in retries every 3 to 10 s, so a printer that can be reached is back within this time.
    static constexpr std::chrono::milliseconds SWITCH_TIMEOUT{12000};
    // What the plug-in itself takes to give up on a connect.
    static constexpr std::chrono::milliseconds RECONNECT_TIMEOUT{24000};

    explicit BBLLanLink(Hooks hooks) : m_hooks(std::move(hooks)) {}

    int  connect(const Target& target);
    int  disconnect();
    void set_result_fn(ResultFn fn);
    // What the plug-in reports about its LAN connection (a ConnectStatus).
    void on_result(int state, const std::string& dev_id, const std::string& msg);

private:
    enum class State { Idle, Connecting, Up, Lost };

    int  connect_now(const Target& target);
    void finish_disconnect(); // once the abandoned connection is back
    void give_up(unsigned int attempt);

    const Hooks           m_hooks;
    std::mutex            m_mutex;      // never held while calling a hook or m_result_fn
    ResultFn              m_result_fn;
    State                 m_state     = State::Idle;
    bool                  m_abandoned = false; // the connection is no longer wanted: disconnect it once it is back
    std::optional<Target> m_current;           // what the plug-in is connected, or reconnecting, to
    std::optional<Target> m_next;              // what to connect to after that disconnect
    unsigned int          m_attempt   = 0;     // of the latest connect() or disconnect(), to drop stale timeouts
};

} // namespace Slic3r

#endif
