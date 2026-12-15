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
    /// \brief Represents the friends of the player, and what each side shows the other of its game.
    class Roster
    {
    public:

        /// \brief Specifies what a friend is doing on the service.
        enum class Status : UInt8
        {
            Offline, ///< Is signed out, or chose to look it.
            Online,  ///< Is signed in and around.
            Busy,    ///< Is signed in and asked not to be disturbed.
            Away,    ///< Is signed in and has not touched the machine for a while.
        };

        /// \brief Specifies what another player is to the player.
        enum class Relation : UInt8
        {
            None,    ///< Is nothing to the player.
            Friend,  ///< Is a friend.
            Blocked, ///< Is blocked or ignored.
            Asked,   ///< Asked the player to be a friend.
            Asking,  ///< Was asked by the player to be a friend.
        };

        /// \brief Specifies the sizes an avatar is kept in.
        enum class Scale : UInt8
        {
            Small,  ///< Measures 32 pixels a side.
            Medium, ///< Measures 64 pixels a side.
            Large,  ///< Measures 184 pixels a side.
        };

    public:

        /// \brief Destroys the roster.
        virtual ~Roster() = default;

        /// \brief Gets the friends of the player.
        ///
        /// \return The friends, which live until the next call.
        virtual ConstSpan<Player> GetFriends() = 0;

        /// \brief Gets the name a player goes by.
        ///
        /// \param Friend The friend, or any player the service has shown the game.
        /// \return The name, which lives until the next call, or empty while the service has not told it.
        virtual Text GetName(Player Friend) const = 0;

        /// \brief Gets what a friend is doing on the service.
        ///
        /// \param Friend The friend to ask about.
        /// \return The status the friend shows.
        virtual Status GetStatus(Player Friend) const = 0;

        /// \brief Gets the lobby a friend is in.
        ///
        /// \param Friend The friend to ask about.
        /// \return The lobby, or 0 when the friend is in none or plays nothing.
        virtual Lobby GetLobby(Player Friend) const = 0;

        /// \brief Reads the avatar of a player, which \ref Handler::OnFriend tells of once it is there to read.
        ///
        /// \param Friend The friend, or any player the service has shown the game.
        /// \param Size   The size to read the avatar in.
        /// \param Pixels Receives the pixels row by row, four bytes each as red, green, blue and alpha.
        /// \return The number of pixels a side, or 0 while the service has not brought the avatar down.
        virtual UInt32 GetAvatar(Player Friend, Scale Size, Ref<Sequence<Byte>> Pixels) const = 0;

        /// \brief Sets one line of what the player's friends are shown about the game.
        ///
        /// \param Key   The key of the line, as the application's presence is laid out on the service.
        /// \param Value The value to show, or empty to show the line no longer.
        virtual void SetPresence(Text Key, Text Value) = 0;

        /// \brief Gets one line of what a friend shows about the game.
        ///
        /// \param Friend The friend to ask about.
        /// \param Key    The key of the line.
        /// \return The value, which lives until the next call, or empty when the friend shows none.
        virtual Text GetPresence(Player Friend, Text Key) const = 0;

        /// \brief Shows the player's friends nothing about the game any longer.
        virtual void ClearPresence() = 0;

        /// \brief Invites a friend to the player's game, which \ref Handler::OnSummon tells the friend's game of.
        ///
        /// \param Friend  The friend to invite.
        /// \param Command The text that says how to join, handed to the friend's game as it is.
        virtual void Invite(Player Friend, Text Command) = 0;

        /// \brief Asks the service for the name, avatar and presence of a player that is no friend.
        ///
        /// \param Other The player to ask about, such as a member of a lobby or the owner of a rank.
        /// \return `true` when the name and avatar are there already, `false` when \ref Handler::OnFriend tells later.
        virtual Bool Fetch(Player Other) = 0;

        /// \brief Gets what another player is to the player.
        ///
        /// \param Other The player to ask about.
        /// \return The relation between both.
        virtual Relation GetRelation(Player Other) const = 0;

        /// \brief Gets the application a friend plays.
        ///
        /// \param Friend The friend to ask about.
        /// \return The application as the service numbers it, or 0 when the friend plays nothing.
        virtual UInt32 GetApplication(Player Friend) const = 0;
    };
}