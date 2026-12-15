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
    /// \brief Represents the leaderboards of the application, which rank players by the best score each sent.
    class Ranking
    {
    public:

        /// \brief Identifies a leaderboard the service found, 0 naming none.
        using Board  = UInt64;

        /// \brief The function handed the leaderboard a name stands for, or 0 when the service knows none by it.
        using Found  = Delegate<void(Board)>;

        /// \brief The function told whether the service took a score, and handed the rank it earned or 0 for none.
        using Placed = Delegate<void(Bool, UInt32)>;

        /// \brief Specifies where the ranks of a range are counted from.
        enum class Scope : UInt8
        {
            Global,  ///< Counts from the top of the leaderboard, whose first rank is 1.
            Around,  ///< Counts from the player's own rank, which is 0, with the ranks above it below zero.
            Friends, ///< Lists the player and their friends, whatever the range.
        };

        /// \brief Specifies which scores a leaderboard ranks first.
        enum class Order : UInt8
        {
            Ascending,  ///< Ranks the lowest score first.
            Descending, ///< Ranks the highest score first.
        };

        /// \brief Specifies what the scores of a leaderboard measure.
        enum class Format : UInt8
        {
            Number,       ///< Measures a plain number.
            Seconds,      ///< Measures a time in seconds.
            Milliseconds, ///< Measures a time in milliseconds.
        };

        /// \brief Represents one player's place on a leaderboard.
        struct Entry final
        {
            /// The player the place belongs to.
            Player           Owner   = 0;

            /// The rank the player holds, the best being 1.
            UInt32           Rank    = 0;

            /// The best score the player sent.
            SInt32           Score   = 0;

            /// The numbers the player sent along with the score, which the game alone gives a meaning.
            Sequence<SInt32> Details;
        };

        /// \brief The function handed the places of a range in order of rank, or none when the service refused.
        using Listed = Delegate<void(ConstSpan<Entry>)>;

    public:

        /// \brief Destroys the ranking.
        virtual ~Ranking() = default;

        /// \brief Finds a leaderboard by name.
        ///
        /// \param Name     The name the application gave the leaderboard on the service.
        /// \param Callback The function handed the leaderboard on a later poll.
        virtual void Find(Text Name, AnyRef<Found> Callback) = 0;

        /// \brief Finds a leaderboard by name, creating it when the service knows none by it.
        ///
        /// \param Name     The name of the leaderboard.
        /// \param Sort     The scores ranked first, when the leaderboard is created.
        /// \param Measure  The thing the scores measure, when the leaderboard is created.
        /// \param Callback The function handed the leaderboard on a later poll.
        virtual void Create(Text Name, Order Sort, Format Measure, AnyRef<Found> Callback) = 0;

        /// \brief Sends a score of the player to a leaderboard.
        ///
        /// \param Target   The leaderboard to send to.
        /// \param Score    The score to send.
        /// \param Details  The numbers kept along with the score, at most 64, or none.
        /// \param Force    `true` to replace the player's score whatever it was, `false` to keep the better of both.
        /// \param Callback The function told the outcome on a later poll, or nothing to drop it.
        virtual void Submit(
            Board             Target,
            SInt32            Score,
            ConstSpan<SInt32> Details,
            Bool              Force,
            AnyRef<Placed>    Callback) = 0;

        /// \brief Reads a range of the places on a leaderboard.
        ///
        /// \param Target   The leaderboard to read.
        /// \param From     The rank the range is counted from.
        /// \param First    The first rank of the range.
        /// \param Last     The last rank of the range, which is read as well.
        /// \param Callback The function handed the places on a later poll.
        virtual void Fetch(Board Target, Scope From, SInt32 First, SInt32 Last, AnyRef<Listed> Callback) = 0;

        /// \brief Reads the places some players hold on a leaderboard.
        ///
        /// \param Target   The leaderboard to read.
        /// \param Owners   The players whose places are read, at most 100.
        /// \param Callback The function handed the places of the players that hold one on a later poll.
        virtual void Fetch(Board Target, ConstSpan<Player> Owners, AnyRef<Listed> Callback) = 0;

        /// \brief Gets how many players hold a place on a leaderboard.
        ///
        /// \param Target The leaderboard to ask about.
        /// \return The number of places, as of the last time the service told of the leaderboard.
        virtual UInt32 GetCount(Board Target) const = 0;

        /// \brief Gets the name of a leaderboard.
        ///
        /// \param Target The leaderboard to ask about.
        /// \return The name, which lives until the next call.
        virtual Text GetName(Board Target) const = 0;

        /// \brief Gets which scores a leaderboard ranks first.
        ///
        /// \param Target The leaderboard to ask about.
        /// \return The scores ranked first.
        virtual Order GetOrder(Board Target) const = 0;

        /// \brief Gets what the scores of a leaderboard measure.
        ///
        /// \param Target The leaderboard to ask about.
        /// \return The thing the scores measure.
        virtual Format GetFormat(Board Target) const = 0;
    };
}