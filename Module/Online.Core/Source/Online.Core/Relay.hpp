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

#include "Common.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online
{
    /// \brief Represents the service's relay, which carries messages between machines that hide their addresses.
    class Relay
    {
    public:

        /// \brief Represents how well a peer is reached.
        struct Quality final
        {
            /// The round trip to the peer and back, in milliseconds.
            UInt32 Latency  = 0;

            /// The share of packets that arrive, from 0 to 1 and the worse of both ways, or below 0 while unmeasured.
            Real32 Delivery = 0.0f;

            /// The number of bytes taken and not yet sent.
            UInt32 Pending  = 0;
        };

    public:

        /// \brief Destroys the relay.
        virtual ~Relay() = default;

        /// \brief Accepts every peer that reaches for this machine on a port, which \ref Handler::OnConnect tells of.
        ///
        /// \param Port The port to accept on, a number both sides agree on, while no other port is accepted on.
        /// \return `true` when peers are accepted, `false` when the service refused the port.
        virtual Bool Listen(UInt32 Port) = 0;

        /// \brief Stops accepting peers and ends every one accepted, without \ref Handler::OnDisconnect being told.
        virtual void Shut() = 0;

        /// \brief Reaches for a player or game server that listens, which \ref Handler::OnConnect tells of once there.
        ///
        /// \param Remote The player or game server to reach for.
        /// \param Port   The port the other side listens on.
        /// \return The peer, which exchanges nothing until it is told of, or 0 when the service refused.
        virtual Link Connect(Player Remote, UInt32 Port) = 0;

        /// \brief Ends a peer once what it was sent has gone out, without \ref Handler::OnDisconnect being told.
        ///
        /// \param Peer The peer to end.
        virtual void Close(Link Peer) = 0;

        /// \brief Sends a message to a peer.
        ///
        /// \param Peer     The peer to send to.
        /// \param Reliable `true` for a message that always arrives and in order, `false` for one that may be lost.
        /// \param Message  The payload, which is copied.
        /// \return `true` when the message was taken, `false` when the peer is gone or too far behind.
        virtual Bool Send(Link Peer, Bool Reliable, ConstSpan<Byte> Message) = 0;

        /// \brief Sends what a peer was handed now, without waiting for more to send along.
        ///
        /// \param Peer The peer to send to.
        virtual void Flush(Link Peer) = 0;

        /// \brief Measures how well a peer is reached.
        ///
        /// \param Peer   The peer to measure.
        /// \param Output Receives the measures of the peer.
        /// \return `true` when the peer was measured, `false` when it is gone.
        virtual Bool GetQuality(Link Peer, Ref<Quality> Output) const = 0;

        /// \brief Checks whether the service's relays are found, before which reaching a peer takes longer.
        ///
        /// \return `true` once the relays are found, `false` while they are looked for or out of reach.
        virtual Bool IsReady() const = 0;

        /// \brief Posts a message to a player without a link, which \ref Handler::OnPost hands their game.
        ///
        /// \param Remote   The player or game server to post to, which is heard from now on.
        /// \param Reliable `true` for a message that always arrives and in order, `false` for one that may be lost.
        /// \param Message  The payload, which is copied.
        /// \return `true` when the message was taken, `false` when the player cannot be posted to.
        virtual Bool Post(Player Remote, Bool Reliable, ConstSpan<Byte> Message) = 0;

        /// \brief Stops hearing a player that was posted to or let in, and lets go of the route to them.
        ///
        /// \param Remote The player to stop hearing.
        virtual void Part(Player Remote) = 0;
    };
}