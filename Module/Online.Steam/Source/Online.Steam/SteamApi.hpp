// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#pragma once

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include <Online.Core/Common.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // Every interface of the runtime is opaque, and only ever held by the pointer its accessor hands out.
    struct ISteamApps;
    struct ISteamFriends;
    struct ISteamGameServer;
    struct ISteamGameServerStats;
    struct ISteamInventory;
    struct ISteamMatchmaking;
    struct ISteamNetworkingMessages;
    struct ISteamNetworkingSockets;
    struct ISteamNetworkingUtils;
    struct ISteamRemoteStorage;
    struct ISteamUser;
    struct ISteamUserStats;
    struct ISteamUtils;

    /// \brief The text of a name or key handed to the runtime, which takes none longer and reads it up to a terminator.
    using Label = String<260>;

    /// \brief Mirrors the values of `EResult` the module tells apart.
    enum class Result : SInt32
    {
        Success = 1, ///< Says the runtime did what it was asked.
    };

    /// \brief Mirrors `ESteamNetworkingConnectionState`, which says how far along a relayed connection is.
    enum class ConnectionState : SInt32
    {
        None       = 0, ///< Names a connection that is gone.
        Connecting = 1, ///< Waits for the side reached for to accept.
        Routing    = 2, ///< Looks for a route through the relays.
        Connected  = 3, ///< Exchanges messages.
        Closed     = 4, ///< Was ended by the other side.
        Broken     = 5, ///< Was lost, or never got through.
    };

#pragma pack(push, 1)

    /// \brief Mirrors `CSteamID` and `CGameID`, whose 64 bits the runtime never aligns.
    struct Identifier final
    {
        /// The 64 bits of the identifier.
        UInt64 Value = 0;
    };

    /// \brief Mirrors `SteamNetworkingIdentity`, which says who is at one end of a relayed connection.
    struct NetworkingIdentity final
    {
        /// The kind of identity held, 16 for a player or game server.
        SInt32           Type   = 0;

        /// The number of bytes the identity takes, 8 for a player or game server.
        SInt32           Size   = 0;

        /// The player or game server, when the identity holds one.
        UInt64           Player = 0;

        /// The room the runtime keeps for the larger kinds of identity.
        Array<Byte, 120> Rest;
    };

#pragma pack(pop)

#if   defined(ZY_PLATFORM_WINDOWS)
#pragma pack(push, 8)
#else
#pragma pack(push, 4)
#endif

    /// \brief Mirrors `CallbackMsg_t`, which holds one callback taken off a pipe.
    struct CallbackMsg final
    {
        /// The user the callback is for.
        SInt32    User     = 0;

        /// The number the runtime knows the callback by.
        SInt32    Callback = 0;

        /// The payload of the callback, which lives until the callback is freed.
        Ptr<Byte> Data     = nullptr;

        /// The size of the payload, in bytes.
        SInt32    Size     = 0;
    };

    /// \brief Mirrors `SteamAPICallCompleted_t`, which says the answer to a call is there to fetch.
    struct CallCompleted final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 703;

        /// The call that was answered.
        UInt64 Call     = 0;

        /// The number the runtime knows the answer's payload by.
        SInt32 Callback = 0;

        /// The size of the answer's payload, in bytes.
        UInt32 Size     = 0;
    };

    /// \brief Mirrors `SteamServerConnectFailure_t`, which says the service could not be reached.
    struct ServerConnectFailure final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 102;

        /// The reason the service gave.
        Result Code     = Result::Success;

        /// `true` while the runtime keeps trying, `false` once it gave up.
        Bool   Retrying = false;
    };

    /// \brief Mirrors `ValidateAuthTicketResponse_t`, which says whether a guest's ticket holds.
    struct ValidateAuthTicketResponse final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 143;

        /// The guest the ticket claims to be.
        Identifier Guest;

        /// The verdict, 0 when the ticket holds.
        SInt32     Response = 0;

        /// The player that owns the application the guest plays, which differs when it is borrowed.
        Identifier Owner;
    };

    /// \brief Mirrors `GetAuthSessionTicketResponse_t`, which says whether the service stands behind a ticket.
    struct GetAuthSessionTicketResponse final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 163;

        /// The ticket the service decided on.
        UInt32 Ticket = 0;

        /// The outcome of the request.
        Result Code   = Result::Success;
    };

    /// \brief Mirrors `GetTicketForWebApiResponse_t`, which carries a ticket written for a web server.
    struct GetTicketForWebApiResponse final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 168;

        /// The ticket the service wrote.
        UInt32            Ticket = 0;

        /// The outcome of the request.
        Result            Code   = Result::Success;

        /// The number of bytes the ticket takes.
        SInt32            Size   = 0;

        /// The bytes of the ticket.
        Array<Byte, 2560> Proof;
    };

    /// \brief Mirrors `PersonaStateChange_t`, which says something about a player changed.
    struct PersonaStateChange final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 304;

        /// The player that changed.
        UInt64 Player = 0;

        /// The things that changed, as `EPersonaChange` flags them.
        SInt32 Flags  = 0;
    };

    /// \brief Mirrors `GameOverlayActivated_t`, which says the overlay opened or closed.
    struct GameOverlayActivated final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 331;

        /// The state of the overlay, 1 when it opened and 0 when it closed.
        UInt8  Active      = 0;

        /// `true` when the player opened the overlay, `false` when the game did.
        Bool   Initiated   = false;

        /// The application the overlay belongs to.
        UInt32 Application = 0;

        /// The process the overlay belongs to.
        UInt32 Process     = 0;
    };

    /// \brief Mirrors `GameLobbyJoinRequested_t`, which says the player asked to join a friend's lobby.
    struct GameLobbyJoinRequested final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 333;

        /// The lobby the player asked to join.
        Identifier Lobby;

        /// The friend whose lobby it is.
        Identifier Friend;
    };

    /// \brief Mirrors `AvatarImageLoaded_t`, which says a player's avatar is there to read.
    struct AvatarImageLoaded final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 334;

        /// The player the avatar belongs to.
        Identifier Player;

        /// The image the avatar is read from.
        SInt32     Image  = 0;

        /// The width of the image, in pixels.
        SInt32     Width  = 0;

        /// The height of the image, in pixels.
        SInt32     Height = 0;
    };

    /// \brief Mirrors `GameRichPresenceJoinRequested_t`, which says the player accepted an invitation to a game.
    struct GameRichPresenceJoinRequested final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 337;

        /// The friend that invited the player.
        Identifier       Friend;

        /// The text the friend's game invited with.
        Array<Char, 256> Command;
    };

    /// \brief Mirrors `LobbyInvite_t`, which says a friend invited the player to a lobby.
    struct LobbyInvite final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 503;

        /// The friend that invited the player.
        UInt64 Friend = 0;

        /// The lobby the player is invited to.
        UInt64 Lobby  = 0;

        /// The game the lobby belongs to.
        UInt64 Game   = 0;
    };

    /// \brief Mirrors `LobbyEnter_t`, which answers the joining of a lobby.
    struct LobbyEnter final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 504;

        /// The lobby that was asked for.
        UInt64 Lobby       = 0;

        /// The permissions the player holds in the lobby, which the runtime no longer fills.
        UInt32 Permissions = 0;

        /// `true` when only invited players may join, `false` otherwise.
        Bool   Locked      = false;

        /// The outcome, 1 when the player is in.
        UInt32 Response    = 0;
    };

    /// \brief Mirrors `LobbyDataUpdate_t`, which says the data of a lobby or of a member changed.
    struct LobbyDataUpdate final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 505;

        /// The lobby that changed.
        UInt64 Lobby   = 0;

        /// The member whose data changed, or the lobby itself when its own data did.
        UInt64 Member  = 0;

        /// The outcome, 1 when the data is there to read.
        UInt8  Success = 0;
    };

    /// \brief Mirrors `LobbyChatUpdate_t`, which says a member entered or left a lobby.
    struct LobbyChatUpdate final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 506;

        /// The lobby that changed.
        UInt64 Lobby   = 0;

        /// The member that entered or left.
        UInt64 Changed = 0;

        /// The member that caused the change, which differs when one removes another.
        UInt64 Maker   = 0;

        /// The change, as `EChatMemberStateChange` flags it.
        UInt32 Change  = 0;
    };

    /// \brief Mirrors `LobbyChatMsg_t`, which says a message was sent to a lobby.
    struct LobbyChatMsg final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 507;

        /// The lobby the message was sent to.
        UInt64 Lobby  = 0;

        /// The member that sent the message.
        UInt64 Member = 0;

        /// The kind of entry, as `EChatEntryType` numbers it.
        UInt8  Kind   = 0;

        /// The index the lobby keeps the message under.
        UInt32 Entry  = 0;
    };

    /// \brief Mirrors `LobbyMatchList_t`, which answers a search for lobbies.
    struct LobbyMatchList final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 510;

        /// The number of lobbies that matched.
        UInt32 Count = 0;
    };

    /// \brief Mirrors `LobbyCreated_t`, which answers the creation of a lobby.
    struct LobbyCreated final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 513;

        /// The outcome of the request.
        Result Code  = Result::Success;

        /// The lobby that was created.
        UInt64 Lobby = 0;
    };

    /// \brief Mirrors `DlcInstalled_t`, which says content finished installing.
    struct DlcInstalled final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1005;

        /// The content that was installed.
        UInt32 Content = 0;
    };

    /// \brief Mirrors `UserStatsStored_t`, which says whether the service kept the statistics sent to it.
    struct UserStatsStored final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1102;

        /// The game the statistics belong to.
        UInt64 Game = 0;

        /// The outcome of the request.
        Result Code = Result::Success;
    };

    /// \brief Mirrors `LeaderboardFindResult_t`, which answers the search for a leaderboard.
    struct LeaderboardFindResult final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1104;

        /// The leaderboard that was found.
        UInt64 Board = 0;

        /// The outcome, 1 when the leaderboard exists.
        UInt8  Found = 0;
    };

    /// \brief Mirrors `LeaderboardScoresDownloaded_t`, which answers the reading of a leaderboard.
    struct LeaderboardScoresDownloaded final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1105;

        /// The leaderboard that was read.
        UInt64 Board   = 0;

        /// The handle the places are read through.
        UInt64 Entries = 0;

        /// The number of places read.
        SInt32 Count   = 0;
    };

    /// \brief Mirrors `LeaderboardScoreUploaded_t`, which answers the sending of a score.
    struct LeaderboardScoreUploaded final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1106;

        /// The outcome, 1 when the service took the score.
        UInt8  Success  = 0;

        /// The leaderboard the score was sent to.
        UInt64 Board    = 0;

        /// The score that was sent.
        SInt32 Score    = 0;

        /// The effect, 1 when the score replaced the one the player held.
        UInt8  Changed  = 0;

        /// The rank the player holds now.
        SInt32 Rank     = 0;

        /// The rank the player held before, or 0 when they held none.
        SInt32 Previous = 0;
    };

    /// \brief Mirrors `LeaderboardEntry_t`, which holds one place read from a leaderboard.
    struct LeaderboardEntry final
    {
        /// The player the place belongs to.
        Identifier Player;

        /// The rank the player holds, the best being 1.
        SInt32     Rank    = 0;

        /// The best score the player sent.
        SInt32     Score   = 0;

        /// The number of details kept with the score.
        SInt32     Details = 0;

        /// The content attached to the score.
        UInt64     Content = 0;
    };

    /// \brief Mirrors `FriendGameInfo_t`, which says what a friend plays.
    struct FriendGameInfo final
    {
        /// The game the friend plays.
        Identifier Game;

        /// The IPv4 address of the server the friend plays on.
        UInt32     Address = 0;

        /// The port the server takes players on.
        UInt16     Port    = 0;

        /// The port the server answers queries on.
        UInt16     Query   = 0;

        /// The lobby the friend is in.
        Identifier Lobby;
    };

    /// \brief Mirrors `SteamNetConnectionInfo_t`, which describes a relayed connection.
    struct NetConnectionInfo final
    {
        /// The player or game server at the other end.
        NetworkingIdentity Identity;

        /// The value the game attached to the connection.
        SInt64             Data     = 0;

        /// The listener that accepted the connection, or 0 when this side reached for the other.
        UInt32             Listener = 0;

        /// The address of the other end, which a relayed connection never shows.
        Array<Byte, 18>    Address;

        /// The bytes the runtime skips to align what follows.
        UInt16             Padding  = 0;

        /// The data center the other end is reached through.
        UInt32             Remote   = 0;

        /// The data center this end is reached through.
        UInt32             Relay    = 0;

        /// The point the connection is at.
        ConnectionState    State    = ConnectionState::None;

        /// The reason the connection ended, as `ESteamNetConnectionEnd` numbers it.
        SInt32             Reason   = 0;

        /// The reason the connection ended, in words.
        Array<Char, 128>   Debug;

        /// The description of the connection, in words.
        Array<Char, 128>   Description;

        /// The traits of the connection, as `k_nSteamNetworkConnectionInfoFlags` flags them.
        SInt32             Flags    = 0;

        /// The room the runtime keeps for what it adds later.
        Array<UInt32, 63>  Reserved;
    };

    /// \brief Mirrors `SteamNetConnectionStatusChangedCallback_t`, which says a relayed connection moved on.
    struct NetConnectionStatusChanged final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1221;

        /// The connection that moved on.
        UInt32            Connection = 0;

        /// The connection as it is now.
        NetConnectionInfo Info;

        /// The point the connection was at before.
        ConnectionState   Previous   = ConnectionState::None;
    };

    /// \brief Mirrors `SteamServersConnected_t`, which says the service is reached.
    struct ServersConnected final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 101;
    };

    /// \brief Mirrors `SteamServersDisconnected_t`, which says the service is out of reach.
    struct ServersDisconnected final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 103;

        /// The reason the service gave.
        Result Code = Result::Success;
    };

    /// \brief Mirrors `FriendRichPresenceUpdate_t`, which says what a player shows about their game changed.
    struct FriendRichPresenceUpdate final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 336;

        /// The player whose presence changed.
        Identifier Friend;

        /// The application the presence belongs to.
        UInt32     Application = 0;
    };

    /// \brief Mirrors `LobbyGameCreated_t`, which says where the game of a lobby is played.
    struct LobbyGameCreated final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 509;

        /// The lobby whose game is played.
        UInt64 Lobby   = 0;

        /// The game server or player that hosts the game.
        UInt64 Host    = 0;

        /// The IPv4 address of the host, or 0 when it is reached by identity.
        UInt32 Address = 0;

        /// The port of the host.
        UInt16 Port    = 0;
    };

    /// \brief Mirrors `SteamShutdown_t`, which says the service wants the game to end.
    struct Shutdown final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 704;
    };

    /// \brief Mirrors `NewUrlLaunchParameters_t`, which says the service handed the running game a new command.
    struct LaunchParameters final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1014;
    };

    /// \brief Mirrors `UserStatsReceived_t`, which says a player's statistics are there to read.
    struct UserStatsReceived final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1101;

        /// The game the statistics belong to.
        UInt64     Game   = 0;

        /// The outcome of the request.
        Result     Code   = Result::Success;

        /// The player the statistics belong to.
        Identifier Player;
    };

    /// \brief Mirrors `UserAchievementIconFetched_t`, which says an achievement's icon is there to read.
    struct UserAchievementIconFetched final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1109;

        /// The game the achievement belongs to.
        Identifier       Game;

        /// The name of the achievement.
        Array<Char, 128> Name;

        /// `true` for the icon of the earned achievement, `false` for the one shown before.
        Bool             Achieved = false;

        /// The image the icon is read from.
        SInt32           Image    = 0;
    };

    /// \brief Mirrors `GlobalAchievementPercentagesReady_t`, which answers the request for achievement shares.
    struct GlobalAchievementPercentagesReady final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1110;

        /// The game the shares belong to.
        UInt64 Game = 0;

        /// The outcome of the request.
        Result Code = Result::Success;
    };

    /// \brief Mirrors `SteamNetworkingMessagesSessionRequest_t`, which says a player posted to this machine first.
    struct MessagesSessionRequest final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1251;

        /// The player that posted.
        NetworkingIdentity Remote;
    };

    /// \brief Mirrors `SteamNetworkingMessagesSessionFailed_t`, which says a post could not reach its player.
    struct MessagesSessionFailed final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1252;

        /// The connection the posts travelled on, as it ended.
        NetConnectionInfo Info;
    };

    /// \brief Mirrors `RemoteStorageFileWriteAsyncComplete_t`, which says whether a file was written.
    struct RemoteStorageFileWriteAsyncComplete final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1331;

        /// The outcome of the request.
        Result Code = Result::Success;
    };

    /// \brief Mirrors `RemoteStorageFileReadAsyncComplete_t`, which says the bytes of a file are there to fetch.
    struct RemoteStorageFileReadAsyncComplete final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1332;

        /// The call the bytes are fetched by.
        UInt64 Call   = 0;

        /// The outcome of the request.
        Result Code   = Result::Success;

        /// The place in the file the bytes start at.
        UInt32 Offset = 0;

        /// The number of bytes read.
        UInt32 Read   = 0;
    };

    /// \brief Mirrors `RemoteStorageLocalFileChange_t`, which says the service changed files on this machine.
    struct RemoteStorageLocalFileChange final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1333;
    };

    /// \brief Mirrors `MicroTxnAuthorizationResponse_t`, which says the player decided on a purchase.
    struct MicroTxnAuthorizationResponse final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 152;

        /// The application the purchase belongs to.
        UInt32 Application = 0;

        /// The order the purchase was opened under.
        UInt64 Order       = 0;

        /// The decision, 1 when the player approved the purchase.
        UInt8  Authorized  = 0;
    };

    /// \brief Mirrors `SteamInventoryResultReady_t`, which says a result of the inventory is there to read.
    struct InventoryResultReady final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 4700;

        /// The result that is there to read.
        SInt32 Handle = 0;

        /// The outcome of the request.
        Result Code   = Result::Success;
    };

    /// \brief Mirrors `SteamInventoryDefinitionUpdate_t`, which says the kinds of item are there to read.
    struct InventoryDefinitionUpdate final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 4702;
    };

    /// \brief Mirrors `SteamInventoryStartPurchaseResult_t`, which answers the opening of a purchase.
    struct InventoryStartPurchaseResult final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 4704;

        /// The outcome of the request.
        Result Code        = Result::Success;

        /// The order the purchase was opened under.
        UInt64 Order       = 0;

        /// The transaction the purchase was opened under.
        UInt64 Transaction = 0;
    };

    /// \brief Mirrors `SteamInventoryRequestPricesResult_t`, which answers the request for prices.
    struct InventoryRequestPricesResult final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 4705;

        /// The outcome of the request.
        Result         Code     = Result::Success;

        /// The currency the prices are in, as three letters and a terminator.
        Array<Char, 4> Currency;
    };

    /// \brief Mirrors `GSStatsReceived_t`, which says a guest's statistics are there for the server to read.
    struct GSStatsReceived final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1800;

        /// The outcome of the request.
        Result     Code   = Result::Success;

        /// The guest the statistics belong to.
        Identifier Player;
    };

    /// \brief Mirrors `GSStatsStored_t`, which says whether the service kept the statistics a server sent.
    struct GSStatsStored final
    {
        /// The number the runtime knows the callback by.
        static constexpr SInt32 kCallback = 1801;

        /// The outcome of the request.
        Result     Code   = Result::Success;

        /// The guest the statistics belong to.
        Identifier Player;
    };

    /// \brief Mirrors `SteamItemDetails_t`, which holds one stack read from a result of the inventory.
    struct ItemDetails final
    {
        /// The stack, as the service numbers it.
        UInt64 Instance   = 0;

        /// The kind of item the stack holds.
        SInt32 Definition = 0;

        /// The number of items in the stack.
        UInt16 Quantity   = 0;

        /// The traits of the stack, as `ESteamItemFlags` flags them.
        UInt16 Flags      = 0;
    };

    /// \brief Mirrors `SteamNetConnectionRealTimeStatus_t`, which measures a relayed connection.
    struct ConnectionStatus final
    {
        /// The point the connection is at.
        ConnectionState   State      = ConnectionState::None;

        /// The round trip to the other end and back, in milliseconds.
        SInt32            Latency    = 0;

        /// The share of packets that arrive here, from 0 to 1, or below 0 when unknown.
        Real32            Local      = 0.0f;

        /// The share of packets that arrive there, from 0 to 1, or below 0 when unknown.
        Real32            Remote     = 0.0f;

        /// The packets and bytes sent and received each second.
        Array<Real32, 4>  Rates;

        /// The bytes the connection may send each second.
        SInt32            Budget     = 0;

        /// The bytes of unreliable messages waiting to be sent.
        SInt32            Unreliable = 0;

        /// The bytes of reliable messages waiting to be sent.
        SInt32            Reliable   = 0;

        /// The bytes of reliable messages sent and not yet confirmed.
        SInt32            Unacked    = 0;

        /// The time a message sent now waits before it leaves, in microseconds.
        SInt64            Wait       = 0;

        /// The greatest jitter measured, in microseconds.
        SInt32            Jitter     = 0;

        /// The room the runtime keeps for what it adds later.
        Array<UInt32, 15> Reserved;
    };

    /// \brief Mirrors the head of `SteamNetworkingMessage_t`, which the runtime allocates and the module only reads.
    struct NetworkingMessage final
    {
        /// The payload of the message.
        Ptr<void>          Data       = nullptr;

        /// The size of the payload, in bytes.
        SInt32             Size       = 0;

        /// The connection the message came from.
        UInt32             Connection = 0;

        /// The player or game server the message came from.
        NetworkingIdentity Peer;
    };

#pragma pack(pop)

#define ZY_STEAM(Return, Name, Parameters)  \
    using PFN_##Name = Return (*) Parameters; \
    inline PFN_##Name Name = nullptr;
#define ZY_STEAM_METHOD(Return, Interface, Name, Parameters) \
    ZY_STEAM(Return, SteamAPI_##Name, Parameters)
#include "SteamApi.inl"
#undef ZY_STEAM_METHOD
#undef ZY_STEAM
}