#include <catch2/catch_test_macros.hpp>

#include <slic3r/Utils/BBLLanLink.hpp>
#include <slic3r/Utils/bambu_networking.hpp>

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace Slic3r;
using Calls = std::vector<std::string>;

namespace {

// Records what reaches the plug-in and the app, and runs posted work when told to.
struct Fixture
{
    using Posted = std::pair<std::chrono::milliseconds, std::function<void()>>;
    Calls                       plugin, app;
    std::vector<Posted>         posted;
    std::shared_ptr<BBLLanLink> link;
    const BBLLanLink::Target    a{"A", "192.0.2.1", "bblp", "code", true};
    const BBLLanLink::Target    b{"B", "192.0.2.2", "bblp", "code", true};

    Fixture()
    {
        BBLLanLink::Hooks hooks;
        hooks.connect    = [this](const BBLLanLink::Target& t) { plugin.push_back("connect " + t.dev_id + " " + t.host); return 0; };
        hooks.disconnect = [this] { plugin.push_back("disconnect"); return 0; };
        hooks.post       = [this](std::chrono::milliseconds delay, std::function<void()> fn) { posted.emplace_back(delay, std::move(fn)); };
        link = std::make_shared<BBLLanLink>(std::move(hooks));
        link->set_result_fn([this](int state, std::string dev_id, std::string msg) {
            app.push_back(dev_id + " " + std::to_string(state) + (msg.empty() ? "" : " " + msg));
        });
    }

    void run_posted(bool timeouts)
    {
        std::vector<Posted> keep, run;
        for (Posted& p : posted)
            ((p.first.count() == 0 || timeouts) ? run : keep).push_back(std::move(p));
        posted = std::move(keep);
        for (Posted& p : run)
            p.second();
    }

    // Connected to A, whose connection then drops.
    void lose_a()
    {
        link->connect(a);
        link->on_result(ConnectStatusOk, "A", "");
        link->on_result(ConnectStatusLost, "A", "");
        REQUIRE(app == Calls{"A 0", "A 2"});
        plugin.clear();
        app.clear();
    }
};

} // namespace

TEST_CASE("A LAN connection that is up is disconnected at once", "[BBLLanLink]")
{
    Fixture f;
    f.link->connect(f.a);
    f.link->on_result(ConnectStatusOk, "A", "");
    f.link->disconnect();
    f.link->connect(f.b);
    CHECK(f.plugin == Calls{"connect A 192.0.2.1", "disconnect", "connect B 192.0.2.2"});
    CHECK(f.posted.empty());
}

TEST_CASE("A lost LAN connection is left to the plug-in until it is back", "[BBLLanLink]")
{
    Fixture f;
    f.lose_a();
    f.link->on_result(ConnectStatusOk, "A", "");
    CHECK(f.app == Calls{"A 0"});
    CHECK(f.plugin.empty());
    f.link->disconnect();
    CHECK(f.plugin == Calls{"disconnect"});
}

TEST_CASE("A lost LAN connection is disconnected only once it is back", "[BBLLanLink]")
{
    Fixture f;
    f.lose_a();
    CHECK(f.link->disconnect() == 0);
    CHECK(f.plugin.empty());

    // Back, and lost again before the main thread got to it: still not safe.
    f.link->on_result(ConnectStatusOk, "A", "");
    CHECK(f.plugin.empty()); // never from the plug-in's own thread
    f.link->on_result(ConnectStatusLost, "A", "");
    f.run_posted(false);
    CHECK(f.plugin.empty());

    f.link->on_result(ConnectStatusOk, "A", "");
    f.run_posted(false);
    CHECK(f.plugin == Calls{"disconnect"});
    CHECK(f.app.empty()); // the app has left this printer
}

TEST_CASE("Selecting the same printer again keeps its lost LAN connection", "[BBLLanLink]")
{
    Fixture f;
    f.lose_a();
    f.link->disconnect();
    f.link->connect(f.a);
    SECTION("it comes back")
    {
        f.link->on_result(ConnectStatusOk, "A", "");
        f.run_posted(true);
        CHECK(f.app == Calls{"A 0"});
    }
    SECTION("it does not, which the app is told like any failed connect")
    {
        f.run_posted(true);
        CHECK(f.app == Calls{"A 1 -1"});
    }
    CHECK(f.plugin.empty());
}

TEST_CASE("Another printer or address waits for the lost LAN connection", "[BBLLanLink]")
{
    Fixture f;
    f.lose_a();
    f.link->disconnect();
    SECTION("until it is back")
    {
        f.link->connect(f.b);
        CHECK(f.plugin.empty());
        f.link->on_result(ConnectStatusOk, "A", "");
        f.run_posted(false);
        f.link->on_result(ConnectStatusOk, "B", "");
        f.run_posted(true); // the timeout that no longer matters
        CHECK(f.plugin == Calls{"disconnect", "connect B 192.0.2.2"});
        CHECK(f.app == Calls{"B 0"});
    }
    SECTION("but not for ever")
    {
        f.link->connect(f.b);
        f.run_posted(true);
        CHECK(f.plugin == Calls{"connect B 192.0.2.2"});
    }
    SECTION("also when only the address differs, as with a VPN")
    {
        BBLLanLink::Target vpn = f.a;
        vpn.host = "198.51.100.1";
        f.link->connect(vpn);
        CHECK(f.plugin.empty());
        f.run_posted(true);
        CHECK(f.plugin == Calls{"connect A 198.51.100.1"});
    }
    SECTION("unless it is deselected meanwhile")
    {
        f.link->connect(f.b);
        f.link->disconnect();
        f.run_posted(true);
        CHECK(f.plugin.empty());
        CHECK(f.app.empty());
    }
}
