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
    /// \brief Defines the interface the game implements to hear what the service says without being asked.
    class Handler : public Retainable<Handler>
    {
    public:

        /// \brief Destroys the handler.
        virtual ~Handler() = default;

        /// \brief Called when the service comes within reach or goes out of it.
        ///
        /// \param Online `true` when the service answers again, `false` when it stopped answering.
        virtual void OnSession(Bool Online)
        {
        }

        /// \brief Called when the service wants the game to end, which the game does on its own time.
        virtual void OnQuit()
        {
        }

        /// \brief Called when the service hands the running game a new command, which \ref Catalog::GetCommand reads.
        virtual void OnLaunch()
        {
        }

        /// \brief Called when the service's overlay opens over the game or closes.
        ///
        /// \param Shown `true` when the overlay opened, `false` when it closed.
        virtual void OnOverlay(Bool Shown)
        {
        }

        /// \brief Called when content the player owns finishes installing while the game runs.
        ///
        /// \param Content The content installed, as the service numbers it.
        virtual void OnInstall(UInt32 Content)
        {
        }

        /// \brief Called when the player's achievements and statistics arrive after the session opened.
        virtual void OnProgress()
        {
        }

        /// \brief Called when the icon of an achievement is there to read.
        ///
        /// \param Name The name the application gave the achievement on the service.
        virtual void OnIcon(Text Name)
        {
        }

        /// \brief Called when the service changes the player's files on this machine, as \ref Cloud::GetChanges lists.
        virtual void OnCloud()
        {
        }

        /// \brief Called when the player's items change without the game asking, as they do once a purchase is paid.
        virtual void OnItems()
        {
        }

        /// \brief Called when the kinds of item the application has arrive, which \ref Inventory::GetKinds then lists.
        virtual void OnKinds()
        {
        }

        /// \brief Called when the player decides on a purchase the application's own server opened.
        ///
        /// \param Order    The order, as the application's server numbered it.
        /// \param Approved `true` when the player approved the purchase, `false` when they turned it down.
        virtual void OnPurchase(UInt64 Order, Bool Approved)
        {
        }

        /// \brief Called when the name, status, presence or avatar of a friend changes.
        ///
        /// \param Friend The friend that changed.
        virtual void OnFriend(Player Friend)
        {
        }

        /// \brief Called when the player accepts a friend's invitation to their game.
        ///
        /// \param Friend  The friend that invited the player.
        /// \param Command The text the friend's game invited with, which says how to join it.
        virtual void OnSummon(Player Friend, Text Command)
        {
        }

        /// \brief Called when a friend invites the player to a lobby.
        ///
        /// \param Room   The lobby the player is invited to.
        /// \param Friend The friend that invited the player.
        virtual void OnLobbyInvite(Lobby Room, Player Friend)
        {
        }

        /// \brief Called when the player asks the service to join a lobby, which the game answers by joining it.
        ///
        /// \param Room   The lobby the player asked to join.
        /// \param Friend The friend whose lobby it is.
        virtual void OnLobbyRequest(Lobby Room, Player Friend)
        {
        }

        /// \brief Called when a player enters a lobby the player is in.
        ///
        /// \param Room   The lobby that was entered.
        /// \param Member The player that entered.
        virtual void OnLobbyEnter(Lobby Room, Player Member)
        {
        }

        /// \brief Called when a player leaves a lobby the player is in, whether they left, dropped or were removed.
        ///
        /// \param Room   The lobby that was left.
        /// \param Member The player that left.
        virtual void OnLobbyLeave(Lobby Room, Player Member)
        {
        }

        /// \brief Called when the data of a lobby or the traits of one of its members change.
        ///
        /// \param Room   The lobby that changed.
        /// \param Member The member whose traits changed, or 0 when the lobby's own data did.
        virtual void OnLobbyUpdate(Lobby Room, Player Member)
        {
        }

        /// \brief Called for each message a member sends to a lobby the player is in.
        ///
        /// \param Room    The lobby the message was sent to.
        /// \param Member  The member that sent the message.
        /// \param Message The payload, exactly as the sender wrote it.
        virtual void OnLobbyMessage(Lobby Room, Player Member, ConstSpan<Byte> Message)
        {
        }

        /// \brief Called when the owner of a lobby says where its game is played.
        ///
        /// \param Room    The lobby whose game is played.
        /// \param Host    The game server or player that hosts the game, or 0 when only an address is given.
        /// \param Address The IPv4 address of the host in host byte order, or 0 when it is reached by identity.
        /// \param Port    The port of the host.
        virtual void OnLobbyGame(Lobby Room, Player Host, UInt32 Address, UInt16 Port)
        {
        }

        /// \brief Called when the service decides whether an admitted guest is who they claim, and when that changes.
        ///
        /// \param Guest   The guest the service decided on.
        /// \param Owner   The player that owns the application the guest plays, which differs when it is borrowed.
        /// \param Outcome The decision, anything but trusted meaning the guest must be turned away.
        virtual void OnVerdict(Player Guest, Player Owner, Verdict Outcome)
        {
        }

        /// \brief Called when a peer becomes ready to exchange messages, whichever side reached for the other.
        ///
        /// \param Peer   The peer that was opened.
        /// \param Remote The player or game server at the other end.
        virtual void OnConnect(Link Peer, Player Remote)
        {
        }

        /// \brief Called when a peer ends the link, is lost or could not be reached, after which it names nothing.
        ///
        /// \param Peer The peer that was closed.
        /// \param Lost `true` when the peer was lost or never reached, `false` when the other side ended it.
        virtual void OnDisconnect(Link Peer, Bool Lost)
        {
        }

        /// \brief Called for each message received from a peer.
        ///
        /// \param Peer    The peer the message came from.
        /// \param Message The payload, exactly as the sender wrote it.
        virtual void OnMessage(Link Peer, ConstSpan<Byte> Message)
        {
        }

        /// \brief Called when a player the game never posted to posts first, to ask whether they are heard.
        ///
        /// \param Remote The player that posted.
        /// \return `true` to hear the player from now on, `false` to turn them away.
        virtual Bool OnKnock(Player Remote)
        {
            return false;
        }

        /// \brief Called for each message a player posted without a link.
        ///
        /// \param Remote  The player or game server that posted.
        /// \param Message The payload, exactly as the sender wrote it.
        virtual void OnPost(Player Remote, ConstSpan<Byte> Message)
        {
        }

        /// \brief Called when what was posted to a player could not reach them.
        ///
        /// \param Remote The player that could not be reached.
        virtual void OnPart(Player Remote)
        {
        }
    };
}