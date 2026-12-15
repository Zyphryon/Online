# Zyphryon Online

Online services for games built on the [Zyphryon Engine](https://github.com/Zyphryon/Engine).

[Setup](#setup) · [Session](#session) · [Events](#events) · [Game server](#game-server) · [Addresses](#addresses) ·
[Steam runtime](#steam-runtime)

## Setup

Link `ZyOnline`.

```cmake
include(FetchContent)
FetchContent_Declare(ZyOnline GIT_REPOSITORY https://github.com/Zyphryon/Online GIT_TAG main)
FetchContent_MakeAvailable(ZyOnline)

target_link_libraries(MyGame PRIVATE ZyOnline)
```

The Steam link is built by default and does not need the Steamworks SDK to compile. Set `ZY_ONLINE_STEAM` to `OFF`
to leave it out.

## Session

Open a session with an [address](#addresses). `Open` returns nothing when Steam is not running, so check the
session before you use it.

```cpp
#include <Online/Online.hpp>

using namespace ZyPlugin::Online;

// Started outside Steam, the game asks Steam to start it again and this run ends.
if (Online::Relaunch("steam://480"))
{
    return;
}

const Unique<Service> Session = Online::Open("steam://480", Retainer<Handler>::Create());

if (Session)
{
    LOG_I("Signed in as {0}", Session->GetName());

    Session->GetProgress().Unlock("ACH_WIN_ONE_GAME");
    Session->GetProgress().Store(Progress::Reply());

    Session->GetMatchmaker().Create(Matchmaker::Privacy::Public, 4, Matchmaker::Entered([](Lobby Room)
    {
        LOG_I("The lobby {0} is open", Room);
    }));
}
```

Call `Poll` once a frame on the game thread. Callbacks and events only run inside it.

```cpp
Session->Poll();
```

| Area | Getter | Use it for |
| --- | --- | --- |
| `Catalog` | `GetCatalog` | Ownership, downloadable content, build and branch |
| `Roster` | `GetRoster` | Friends, their status and avatars, rich presence and invitations |
| `Progress` | `GetProgress` | Achievements and statistics |
| `Ranking` | `GetRanking` | Leaderboards |
| `Cloud` | `GetCloud` | Save files carried between machines |
| `Inventory` | `GetInventory` | Items, drops, crafting, prices and purchases |
| `Passport` | `GetPassport` | Tickets that prove who the player is |
| `Matchmaker` | `GetMatchmaker` | Lobbies and their search, data, members and messages |
| `Relay` | `GetRelay` | Messages between players and servers that never see each other's address |

## Events

Derive from `Handler` and override the events you need. The rest do nothing.

```cpp
class Events final : public Handler
{
public:

    void OnLobbyRequest(Lobby Room, Player Friend) override
    {
        // The player asked Steam to join a friend's lobby.
    }

    void OnMessage(Link Peer, ConstSpan<Byte> Message) override
    {
        // A peer sent a message through the relay.
    }
};
```

## Game server

`Host` signs the process in as a game server. A server checks the tickets of its guests and is reached through
the same relay as a player.

```cpp
const Unique<Server> Host = Online::Host("steam://480?port=27015&token=…", Retainer<Events>::Create());

Host->GetRelay().Listen(0);

// A guest sends the ticket its passport issued for the server. Handler::OnVerdict tells the outcome.
Host->Admit(Guest, Proof);

// A guest trusted a few seconds ago has achievements and statistics the server reads and changes.
Host->GetReferee().Load(Guest, Referee::Reply([](Bool There) 
{ 

}));

// Once a frame.
Host->Poll();
```

## Addresses

An address names the service and the application. `steam://480` is application 480, and fails to open when Steam
started another one. `steam://` takes whichever application Steam started.

A game server adds its options after a `?`, joined by `&`.

| Option | Default | Meaning |
| --- | --- | --- |
| `port=27015` | `27015` | The port players reach the server on |
| `query=27016` | The game port | The port the server answers queries on |
| `token=…` | None | The game server account to sign in with. Without one the server signs in anonymously |
| `secure=on` | `off` | Guard the server with Valve Anti-Cheat |
| `listen=on` | `off` | The server runs on a player's machine instead of a dedicated one |
| `version=1.2.0.0` | `1.0.0.0` | The version the server reports |

## Steam runtime

The Steam link targets Steamworks SDK 1.65. It loads Valve's runtime when a session opens, so ship the SDK's
`steam_api64.dll`, `libsteam_api.so` or `libsteam_api.dylib` next to your executable. Only Windows has been built
and run so far.

## License

MIT. See [LICENSE](LICENSE).
