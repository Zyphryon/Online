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
    /// \brief Represents the lobbies players gather in before a match, found by what their owners say of them.
    class Matchmaker
    {
    public:

        /// \brief The function handed the lobby the player is now in, or 0 when the service refused.
        using Entered = Delegate<void(Lobby)>;

        /// \brief The function handed the lobbies a search matched, or none when the service refused.
        using Found   = Delegate<void(ConstSpan<Lobby>)>;

        /// \brief Specifies who a lobby lets in.
        enum class Privacy : UInt8
        {
            Private, ///< Lets in only who the members invite.
            Friends, ///< Lets in the friends of the members, and who they invite.
            Public,  ///< Lets in anyone, and is found by searches.
            Hidden,  ///< Lets in anyone, is found by searches, and is not shown to friends.
        };

        /// \brief Specifies how a lobby's data is held against what a search asks for.
        enum class Compare : UInt8
        {
            Equal,          ///< Matches data that is the value.
            Different,      ///< Matches data that is not the value.
            Less,           ///< Matches data below the value.
            LessOrEqual,    ///< Matches data at or below the value.
            Greater,        ///< Matches data above the value.
            GreaterOrEqual, ///< Matches data at or above the value.
            Near,           ///< Matches every lobby and lists the ones nearest the value first, for numbers only.
        };

        /// \brief Specifies how far from the player a search looks.
        enum class Range : UInt8
        {
            Close,  ///< Looks in the player's own region.
            Region, ///< Looks in the player's region and the ones beside it.
            Far,    ///< Looks across half the world.
            World,  ///< Looks everywhere, however slow the lobbies found are to reach.
        };

        /// \brief Represents one thing a lobby's data must say for a search to match it.
        struct Filter final
        {
            /// The key the lobby's data must hold.
            Text    Key;

            /// The value the data is held against.
            Text    Value;

            /// The way the data is held against the value.
            Compare Rule    = Compare::Equal;

            /// `true` to read both as whole numbers, `false` to read them as text.
            Bool    Numeric = false;
        };

        /// \brief Represents what a search asks of the lobbies it finds.
        struct Criteria final
        {
            /// The data a lobby must hold to match, or none to match every lobby.
            ConstSpan<Filter> Filters;

            /// The distance from the player the search looks within.
            Range             Distance = Range::Region;

            /// The number of members a lobby must still have room for, or 0 for any.
            UInt32            Slots    = 0;

            /// The number of lobbies to hand back at most, or 0 for as many as the service gives.
            UInt32            Limit    = 0;
        };

        /// \brief Represents one line of what a lobby says of itself.
        struct Pair final
        {
            /// The key of the line.
            Str Key;

            /// The value the line holds.
            Str Value;
        };

    public:

        /// \brief Destroys the matchmaker.
        virtual ~Matchmaker() = default;

        /// \brief Creates a lobby the player owns and is in.
        ///
        /// \param Reach    The players the lobby lets in.
        /// \param Capacity The number of members the lobby holds at most, the player included.
        /// \param Callback The function handed the lobby on a later poll.
        virtual void Create(Privacy Reach, UInt32 Capacity, AnyRef<Entered> Callback) = 0;

        /// \brief Joins a lobby another player owns.
        ///
        /// \param Room     The lobby to join.
        /// \param Callback The function handed the lobby on a later poll.
        virtual void Join(Lobby Room, AnyRef<Entered> Callback) = 0;

        /// \brief Leaves a lobby, which ends with its last member.
        ///
        /// \param Room The lobby to leave.
        virtual void Leave(Lobby Room) = 0;

        /// \brief Searches the lobbies of the application that let anyone in, the nearest first.
        ///
        /// \param Wanted   The things asked of the lobbies found.
        /// \param Callback The function handed the lobbies on a later poll.
        virtual void Search(ConstRef<Criteria> Wanted, AnyRef<Found> Callback) = 0;

        /// \brief Invites a friend to a lobby, which \ref Handler::OnLobbyInvite tells the friend's game of.
        ///
        /// \param Room   The lobby to invite to, which the player must be in.
        /// \param Friend The friend to invite.
        virtual void Invite(Lobby Room, Player Friend) = 0;

        /// \brief Sends a message to every member of a lobby, the player included.
        ///
        /// \param Room    The lobby to send to, which the player must be in.
        /// \param Message The payload, at most 4096 bytes.
        virtual void Send(Lobby Room, ConstSpan<Byte> Message) = 0;

        /// \brief Gets the member that owns a lobby, which passes to another when the owner leaves.
        ///
        /// \param Room The lobby to ask about.
        /// \return The owner, or 0 when the player is not in the lobby.
        virtual Player GetOwner(Lobby Room) const = 0;

        /// \brief Gets the members of a lobby.
        ///
        /// \param Room The lobby to ask about, which the player must be in.
        /// \return The members, which live until the next call.
        virtual ConstSpan<Player> GetMembers(Lobby Room) = 0;

        /// \brief Sets how many members a lobby holds at most.
        ///
        /// \param Room     The lobby to change, which the player must own.
        /// \param Capacity The number of members to hold at most.
        virtual void SetCapacity(Lobby Room, UInt32 Capacity) = 0;

        /// \brief Gets how many members a lobby holds at most.
        ///
        /// \param Room The lobby to ask about.
        /// \return The number of members the lobby holds at most.
        virtual UInt32 GetCapacity(Lobby Room) const = 0;

        /// \brief Sets who a lobby lets in.
        ///
        /// \param Room  The lobby to change, which the player must own.
        /// \param Reach The players to let in.
        virtual void SetPrivacy(Lobby Room, Privacy Reach) = 0;

        /// \brief Sets whether a lobby takes new members at all.
        ///
        /// \param Room The lobby to change, which the player must own.
        /// \param Open `true` to let players in as its privacy says, `false` to let nobody in.
        virtual void SetOpen(Lobby Room, Bool Open) = 0;

        /// \brief Sets one line of what a lobby says of itself, which searches match against.
        ///
        /// \param Room  The lobby to change, which the player must own.
        /// \param Key   The key of the line.
        /// \param Value The value to hold.
        virtual void SetData(Lobby Room, Text Key, Text Value) = 0;

        /// \brief Gets one line of what a lobby says of itself.
        ///
        /// \param Room The lobby to ask about.
        /// \param Key  The key of the line.
        /// \return The value, which lives until the next call, or empty when the lobby holds none.
        virtual Text GetData(Lobby Room, Text Key) const = 0;

        /// \brief Sets one line of what the player says of themselves to a lobby.
        ///
        /// \param Room  The lobby to tell, which the player must be in.
        /// \param Key   The key of the line.
        /// \param Value The value to hold.
        virtual void SetTrait(Lobby Room, Text Key, Text Value) = 0;

        /// \brief Gets one line of what a member says of themselves to a lobby.
        ///
        /// \param Room   The lobby to ask about, which the player must be in.
        /// \param Member The member to ask about.
        /// \param Key    The key of the line.
        /// \return The value, which lives until the next call, or empty when the member holds none.
        virtual Text GetTrait(Lobby Room, Player Member, Text Key) const = 0;

        /// \brief Asks for the data of a lobby the player is not in, which \ref Handler::OnLobbyUpdate tells of.
        ///
        /// \param Room The lobby to ask about, such as one a friend is in.
        /// \return `true` when the service was asked, `false` when it is out of reach.
        virtual Bool Refresh(Lobby Room) = 0;

        /// \brief Gets every line of what a lobby says of itself.
        ///
        /// \param Room The lobby to ask about.
        /// \return The lines, which live until the next call.
        virtual ConstSpan<Pair> GetEntries(Lobby Room) = 0;

        /// \brief Removes one line of what a lobby says of itself.
        ///
        /// \param Room The lobby to change, which the player must own.
        /// \param Key  The key of the line.
        virtual void Erase(Lobby Room, Text Key) = 0;

        /// \brief Hands a lobby over to another member.
        ///
        /// \param Room   The lobby to hand over, which the player must own.
        /// \param Member The member that owns the lobby afterwards.
        virtual void SetOwner(Lobby Room, Player Member) = 0;

        /// \brief Says where the game of a lobby is played, which \ref Handler::OnLobbyGame tells every member of.
        ///
        /// \param Room    The lobby to change, which the player must own.
        /// \param Host    The game server or player that hosts the game, or 0 when only an address is given.
        /// \param Address The IPv4 address of the host in host byte order, or 0 when it is reached by identity.
        /// \param Port    The port of the host.
        virtual void SetHost(Lobby Room, Player Host, UInt32 Address, UInt16 Port) = 0;

        /// \brief Gets where the game of a lobby is played.
        ///
        /// \param Room    The lobby to ask about, which the player must be in.
        /// \param Address Receives the IPv4 address of the host in host byte order, or 0 when reached by identity.
        /// \param Port    Receives the port of the host.
        /// \return The game server or player that hosts the game, or 0 when the owner said none.
        virtual Player GetHost(Lobby Room, Ref<UInt32> Address, Ref<UInt16> Port) const = 0;
    };
}