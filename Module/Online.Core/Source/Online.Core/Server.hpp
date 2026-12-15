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

#include "Referee.hpp"
#include "Relay.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online
{
    /// \brief Represents this program as a game server, which the service gives an identity and checks tickets for.
    class Server
    {
    public:

        /// \brief Signs the server out.
        virtual ~Server() = default;

        /// \brief Hands every event that arrived since the last call to the handler the server was opened with.
        virtual void Poll() = 0;

        /// \brief Gets who the server is to the service.
        ///
        /// \return The identity players reach for, or 0 until the server is signed in.
        virtual Player GetIdentity() const = 0;

        /// \brief Checks whether the server is signed in to the service.
        ///
        /// \return `true` while the service answers, `false` before it first does and while it is out of reach.
        virtual Bool IsOnline() const = 0;

        /// \brief Hands a guest's ticket to the service to check, which \ref Handler::OnVerdict tells the outcome of.
        ///
        /// \param Guest The player the ticket claims to be.
        /// \param Proof The bytes of the ticket, as the guest sent them.
        /// \return `true` when the service took the ticket to check, `false` when it is malformed, stale or a repeat.
        virtual Bool Admit(Player Guest, ConstSpan<Byte> Proof) = 0;

        /// \brief Tells the service a guest is gone, which every admitted guest must be told of once.
        ///
        /// \param Guest The guest that left.
        virtual void Dismiss(Player Guest) = 0;

        /// \brief Gets the relay players reach the server through.
        ///
        /// \return The relay, which lives as long as the server.
        virtual Ref<Relay> GetRelay() = 0;

        /// \brief Gets the achievements and statistics of the server's guests.
        ///
        /// \return The referee, which lives as long as the server.
        virtual Ref<Referee> GetReferee() = 0;

        /// \brief Checks whether an admitted guest owns content.
        ///
        /// \param Guest   The guest to ask about, whose ticket the service trusted.
        /// \param Content The application or downloadable content, as the service numbers it.
        /// \return `true` when the guest owns the content, `false` when they do not or were never admitted.
        virtual Bool Owns(Player Guest, UInt32 Content) const = 0;

        /// \brief Checks whether the service guards the server against cheats.
        ///
        /// \return `true` once the service says the server is guarded, `false` otherwise.
        virtual Bool IsSecure() const = 0;

        /// \brief Checks whether the service asked the server to restart, as it does once a newer build is out.
        ///
        /// \return `true` when a restart was asked for since the last call, `false` otherwise.
        virtual Bool IsOutdated() = 0;
    };
}