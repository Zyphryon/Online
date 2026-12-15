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
    /// \brief Represents the proof of who a player is, written by one machine for another to check with the service.
    class Passport
    {
    public:

        /// \brief Identifies a ticket the service wrote for the player, 0 naming none.
        using Ticket = UInt32;

        /// \brief The function handed a ticket's bytes once the service stands behind them, or none when it refused.
        using Issued = Delegate<void(ConstSpan<Byte>)>;

    public:

        /// \brief Destroys the passport.
        virtual ~Passport() = default;

        /// \brief Writes a ticket that proves the player to a game server or to another player.
        ///
        /// \param Audience The game server or player the ticket is for, or 0 for whoever is handed it.
        /// \param Callback The function handed the bytes to send on a later poll.
        /// \return The ticket, which proves the player until it is revoked, or 0 when the service refused.
        virtual Ticket Issue(Player Audience, AnyRef<Issued> Callback) = 0;

        /// \brief Writes a ticket that proves the player to a web server, which checks it with the service's web API.
        ///
        /// \param Audience The name the web server checks the ticket under.
        /// \param Callback The function handed the bytes to send on a later poll.
        /// \return The ticket, which proves the player until it is revoked, or 0 when the service refused.
        virtual Ticket Issue(Text Audience, AnyRef<Issued> Callback) = 0;

        /// \brief Takes a ticket back, after which whoever holds it is told the player left.
        ///
        /// \param Proof The ticket to take back.
        virtual void Revoke(Ticket Proof) = 0;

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

        /// \brief Checks whether an admitted guest owns content.
        ///
        /// \param Guest   The guest to ask about, whose ticket the service trusted.
        /// \param Content The application or downloadable content, as the service numbers it.
        /// \return `true` when the guest owns the content, `false` when they do not or were never admitted.
        virtual Bool Owns(Player Guest, UInt32 Content) const = 0;
    };
}