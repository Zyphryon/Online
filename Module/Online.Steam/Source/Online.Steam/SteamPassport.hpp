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
#include <Online.Core/Passport.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the proof of who a player is, as Steam's user interface writes and checks tickets.
    class Passport final : public Online::Passport
    {
    public:

        /// \brief Constructs the passport of the player the runtime was opened for.
        ///
        /// \param Events   The dispatcher that tells of tickets written and guests decided on.
        /// \param Listener The handler told of the guests the service decided on.
        Passport(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener);

        /// \see ZyPlugin::Online::Passport::Issue(Player, AnyRef<Issued>)
        Ticket Issue(Player Audience, AnyRef<Issued> Callback) override;

        /// \see ZyPlugin::Online::Passport::Issue(Text, AnyRef<Issued>)
        Ticket Issue(Text Audience, AnyRef<Issued> Callback) override;

        /// \see ZyPlugin::Online::Passport::Revoke(Ticket)
        void Revoke(Ticket Proof) override;

        /// \see ZyPlugin::Online::Passport::Admit(Player, ConstSpan<Byte>)
        Bool Admit(Player Guest, ConstSpan<Byte> Proof) override;

        /// \see ZyPlugin::Online::Passport::Dismiss(Player)
        void Dismiss(Player Guest) override;

        /// \see ZyPlugin::Online::Passport::Owns(Player, UInt32)
        Bool Owns(Player Guest, UInt32 Content) const override;

    private:

        /// \brief Maximum number of bytes a ticket for a game server or a player takes.
        static constexpr SInt32 kLength = 1024;

        /// \brief Kind of identity that holds a player or game server.
        static constexpr SInt32 kPlayer = 16;

        /// \brief Represents a ticket the service has yet to stand behind.
        struct Draft final
        {
            /// The function to hand the bytes of the ticket to.
            Issued         Callback;

            /// The bytes of the ticket, empty when the service sends them with its answer.
            Sequence<Byte> Proof;
        };

        /// \brief Hands a ticket for a game server or a player to the function waiting for it.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnTicket(ConstRef<GetAuthSessionTicketResponse> Event);

        /// \brief Hands a ticket for a web server to the function waiting for it.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnPass(ConstRef<GetTicketForWebApiResponse> Event);

        /// \brief Tells the handler what the service decided on a guest.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnVerdict(ConstRef<ValidateAuthTicketResponse> Event);

    public:

        /// \brief Reads what the service decided on a guest.
        ///
        /// \param Response The decision as the runtime numbers it.
        /// \return The decision, a number the module does not know reading as invalid.
        static Verdict Judge(SInt32 Response);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<ISteamUser>      mUser;
        Retainer<Handler>    mListener;
        Table<Ticket, Draft> mDrafts;
    };
}