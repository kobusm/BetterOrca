#include "BBLLanLink.hpp"
#include "bambu_networking.hpp"

#include <boost/log/trivial.hpp>

#include <utility>

namespace Slic3r {

int BBLLanLink::connect(const Target& target)
{
    std::chrono::milliseconds timeout;
    unsigned int              attempt;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        attempt = ++m_attempt;
        m_next.reset();
        if (m_state == State::Lost) {
            const bool same = m_current && *m_current == target;
            m_abandoned     = !same;
            if (!same)
                m_next = target;
            timeout = same ? RECONNECT_TIMEOUT : SWITCH_TIMEOUT;
        } else {
            m_abandoned = false;
            timeout     = std::chrono::milliseconds::zero();
        }
    }
    if (timeout == std::chrono::milliseconds::zero())
        return connect_now(target);

    BOOST_LOG_TRIVIAL(info) << "LAN connection is down, waiting for the plug-in to reconnect before connecting, dev_id=" << target.dev_id;
    m_hooks.post(timeout, [weak = weak_from_this(), attempt] {
        if (auto self = weak.lock())
            self->give_up(attempt);
    });
    return 0;
}

int BBLLanLink::connect_now(const Target& target)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_state     = State::Connecting;
        m_abandoned = false;
        m_current   = target;
        m_next.reset();
    }
    return m_hooks.connect(target);
}

int BBLLanLink::disconnect()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        ++m_attempt;
        m_next.reset();
        if (m_state == State::Lost) {
            m_abandoned = true;
            BOOST_LOG_TRIVIAL(info) << "LAN connection is down, disconnecting once the plug-in has reconnected";
            return 0;
        }
        m_state     = State::Idle;
        m_abandoned = false;
        m_current.reset();
    }
    return m_hooks.disconnect();
}

void BBLLanLink::set_result_fn(ResultFn fn)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_result_fn = std::move(fn);
}

void BBLLanLink::on_result(int state, const std::string& dev_id, const std::string& msg)
{
    ResultFn report;
    bool     finish = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (state == ConnectStatusOk) {
            finish  = m_abandoned;
            m_state = State::Up;
        } else if (state == ConnectStatusLost) {
            // A late report about a connection that was disconnected meanwhile changes nothing.
            if (m_state != State::Idle)
                m_state = State::Lost;
        } else if (m_state == State::Connecting) {
            m_state = State::Idle;
        }
        if (!m_abandoned)
            report = m_result_fn;
    }
    if (finish)
        m_hooks.post(std::chrono::milliseconds::zero(), [weak = weak_from_this()] {
            if (auto self = weak.lock())
                self->finish_disconnect();
        });
    if (report)
        report(state, dev_id, msg);
}

void BBLLanLink::finish_disconnect()
{
    std::optional<Target> next;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_abandoned || m_state != State::Up)
            return; // wanted again, or lost again: then its next reconnect comes here
        next        = std::exchange(m_next, std::nullopt);
        m_state     = State::Idle;
        m_abandoned = false;
        m_current.reset();
    }
    m_hooks.disconnect();
    if (next)
        connect_now(*next);
}

void BBLLanLink::give_up(unsigned int attempt)
{
    std::optional<Target> next;
    ResultFn              report;
    std::string           dev_id;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (attempt != m_attempt || m_state != State::Lost)
            return;
        next = m_next;
        if (!next && m_current) {
            report = m_result_fn;
            dev_id = m_current->dev_id;
        }
    }
    if (next) {
        // The plug-in holds one connection, so there is no other way to reach this printer.
        BOOST_LOG_TRIVIAL(warning) << "The previous LAN printer did not come back, connecting anyway, dev_id=" << next->dev_id;
        connect_now(*next);
    } else if (report) {
        report(ConnectStatusFailed, dev_id, "-1");
    }
}

} // namespace Slic3r
