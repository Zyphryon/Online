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

#include "SteamDispatcher.hpp"
#include <Online.Core/Handler.hpp>
#include <Online.Core/Relay.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents Steam's relay network, reached through the sockets interface of a player or a game server.
    class Relay final : public Online::Relay
    {
    public:

        /// \brief Constructs a relay over the sockets and messages interfaces of a player or a game server.
        ///
        /// \param Events   The dispatcher that tells of peers opening and closing and of players posting.
        /// \param Hosted   `true` to reach through the game server's interfaces, `false` through the player's.
        /// \param Listener The handler told of peers and players and handed their messages.
        Relay(Ref<Dispatcher> Events, Bool Hosted, ConstRetainer<Handler> Listener);

        /// \brief Hands every message that arrived since the last call to the handler.
        void Poll();

        /// \see ZyPlugin::Online::Relay::Listen(UInt32)
        Bool Listen(UInt32 Port) override;

        /// \see ZyPlugin::Online::Relay::Shut()
        void Shut() override;

        /// \see ZyPlugin::Online::Relay::Connect(Player, UInt32)
        Link Connect(Player Remote, UInt32 Port) override;

        /// \see ZyPlugin::Online::Relay::Close(Link)
        void Close(Link Peer) override;

        /// \see ZyPlugin::Online::Relay::Send(Link, Bool, ConstSpan<Byte>)
        Bool Send(Link Peer, Bool Reliable, ConstSpan<Byte> Message) override;

        /// \see ZyPlugin::Online::Relay::Flush(Link)
        void Flush(Link Peer) override;

        /// \see ZyPlugin::Online::Relay::GetQuality(Link, Ref<Quality>)
        Bool GetQuality(Link Peer, Ref<Quality> Output) const override;

        /// \see ZyPlugin::Online::Relay::IsReady()
        Bool IsReady() const override;

        /// \see ZyPlugin::Online::Relay::Post(Player, Bool, ConstSpan<Byte>)
        Bool Post(Player Remote, Bool Reliable, ConstSpan<Byte> Message) override;

        /// \see ZyPlugin::Online::Relay::Part(Player)
        void Part(Player Remote) override;

    private:

        /// \brief Maximum number of messages taken from the runtime at once.
        static constexpr SInt32 kBatch    = 64;

        /// \brief Kind of identity that holds a player or game server.
        static constexpr SInt32 kPlayer   = 16;

        /// \brief Flag that asks for a message to arrive, and in order.
        static constexpr SInt32 kReliable = 8;

        /// \brief Flag that finds the route to a player again when the one posted through broke.
        static constexpr SInt32 kRestart  = 32;

        /// \brief Availability that says the relays are found and measured.
        static constexpr SInt32 kCurrent  = 100;

        /// \brief Accepts, opens or closes a peer as its connection moves on.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnStatus(ConstRef<NetConnectionStatusChanged> Event);

        /// \brief Asks the handler whether a player that posted first is heard.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnKnock(ConstRef<MessagesSessionRequest> Event);

        /// \brief Tells the handler a player that was posted to could not be reached.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnFail(ConstRef<MessagesSessionFailed> Event);

        /// \brief Writes the identity the runtime knows a player or game server by.
        ///
        /// \param Remote The player or game server to identify.
        /// \return The identity, as the runtime lays it out.
        static NetworkingIdentity Identify(Player Remote);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<ISteamNetworkingSockets>  mSockets;
        Ptr<ISteamNetworkingMessages> mMessages;
        Ptr<ISteamNetworkingUtils>    mUtils;
        Retainer<Handler>             mListener;
        UInt32                        mGroup;
        UInt32                        mSocket;
    };
}