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

#include "SteamLoader.hpp"
#include "SteamReferee.hpp"
#include "SteamRelay.hpp"
#include <Online.Core/Server.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents this program as a game server of Steam, signed in through the game server interface.
    class Server final : public Online::Server
    {
    public:

        /// \brief Constructs the game server the runtime was opened as.
        ///
        /// \param Runtime  The loader that holds the runtime, which the server keeps until it closes.
        /// \param Listener The handler told of guests decided on and of peers.
        Server(AnyRef<Loader> Runtime, ConstRetainer<Handler> Listener);

        /// \brief Signs the server out and lets go of the runtime.
        ~Server() override;

        /// \see ZyPlugin::Online::Server::Poll()
        void Poll() override;

        /// \see ZyPlugin::Online::Server::GetIdentity()
        Player GetIdentity() const override;

        /// \see ZyPlugin::Online::Server::IsOnline()
        Bool IsOnline() const override;

        /// \see ZyPlugin::Online::Server::Admit(Player, ConstSpan<Byte>)
        Bool Admit(Player Guest, ConstSpan<Byte> Proof) override;

        /// \see ZyPlugin::Online::Server::Dismiss(Player)
        void Dismiss(Player Guest) override;

        /// \see ZyPlugin::Online::Server::GetRelay()
        Ref<Online::Relay> GetRelay() override;

        /// \see ZyPlugin::Online::Server::GetReferee()
        Ref<Online::Referee> GetReferee() override;

        /// \see ZyPlugin::Online::Server::Owns(Player, UInt32)
        Bool Owns(Player Guest, UInt32 Content) const override;

        /// \see ZyPlugin::Online::Server::IsSecure()
        Bool IsSecure() const override;

        /// \see ZyPlugin::Online::Server::IsOutdated()
        Bool IsOutdated() override;

    private:

        /// \brief Maximum number of characters the runtime explains a refusal in.
        static constexpr UInt32         kLength     = 1024;

        /// \brief Mode that checks who players are without guarding the server against cheats.
        static constexpr SInt32         kAuthentic  = 2;

        /// \brief Mode that checks who players are and guards the server against cheats.
        static constexpr SInt32         kSecure     = 3;

        /// \brief Versions of the interfaces the server uses, each ended by a terminator, which the runtime checks.
        static constexpr ConstPtr<Char> kInterfaces =
            "SteamUtils011\0"
            "SteamNetworkingUtils004\0"
            "SteamGameServer015\0"
            "SteamGameServerStats001\0"
            "SteamNetworkingSockets013\0"
            "SteamNetworkingMessages002\0";

        /// \brief Represents what an address asks of a game server.
        struct Setup final
        {
            /// The port players reach the server on.
            UInt16 Port    = 27015;

            /// The port the server answers queries on, 0xFFFF sharing the one players reach it on.
            UInt16 Query   = 0xFFFF;

            /// `true` when the service guards the server against cheats, `false` otherwise.
            Bool   Secure  = false;

            /// `true` when a player's machine hosts the game, `false` when the server runs on a machine of its own.
            Bool   Listen  = false;

            /// The version the server runs, as four numbers parted by dots.
            Str    Version = "1.0.0.0";

            /// The token of the account the server signs in with, or empty to sign in as nobody.
            Str    Token;
        };

        /// \brief Tells the handler what the service decided on a guest.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnVerdict(ConstRef<ValidateAuthTicketResponse> Event);

        /// \brief Logs that the service could not be reached.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnFailure(ConstRef<ServerConnectFailure> Event);

        /// \brief Reads one option of an address into what it asks of the server.
        ///
        /// \param Option The option, as a key and its value parted by `=`.
        /// \param Output Receives what the option asks.
        static void Apply(Text Option, Ref<Setup> Output);

        /// \brief Tells the service which application the server runs, then signs it in.
        ///
        /// \param Wanted      The things the address asks of the server.
        /// \param Application The application the runtime was opened for, as the service numbers it.
        static void Announce(ConstRef<Setup> Wanted, UInt32 Application);

    public:

        /// \brief Opens this program as a game server of Steam.
        ///
        /// \param Address  The application and what is asked of the server, such as `480?port=27015&token=…`.
        /// \param Listener The handler told of guests decided on and of peers.
        /// \return The server, or nothing when the runtime is missing or refuses to start.
        static Unique<Online::Server> Open(Text Address, ConstRetainer<Handler> Listener);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Loader                mLoader;
        Retainer<Handler>     mListener;
        Dispatcher            mDispatcher;
        Ptr<ISteamGameServer> mServer;
        Relay                 mRelay;
        Referee               mReferee;
    };
}