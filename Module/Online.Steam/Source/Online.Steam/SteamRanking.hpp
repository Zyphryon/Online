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
#include <Online.Core/Ranking.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the leaderboards of the application, as Steam's user stats interface keeps them.
    class Ranking final : public Online::Ranking
    {
    public:

        /// \brief Constructs the ranking of the application the runtime was opened for.
        ///
        /// \param Events The dispatcher that brings the answers of the service.
        explicit Ranking(Ref<Dispatcher> Events);

        /// \see ZyPlugin::Online::Ranking::Find(Text, AnyRef<Found>)
        void Find(Text Name, AnyRef<Found> Callback) override;

        /// \see ZyPlugin::Online::Ranking::Create(Text, Order, Format, AnyRef<Found>)
        void Create(Text Name, Order Sort, Format Measure, AnyRef<Found> Callback) override;

        /// \see ZyPlugin::Online::Ranking::Submit(Board, SInt32, ConstSpan<SInt32>, Bool, AnyRef<Placed>)
        void Submit(
            Board             Target,
            SInt32            Score,
            ConstSpan<SInt32> Details,
            Bool              Force,
            AnyRef<Placed>    Callback) override;

        /// \see ZyPlugin::Online::Ranking::Fetch(Board, Scope, SInt32, SInt32, AnyRef<Listed>)
        void Fetch(Board Target, Scope From, SInt32 First, SInt32 Last, AnyRef<Listed> Callback) override;

        /// \see ZyPlugin::Online::Ranking::Fetch(Board, ConstSpan<Player>, AnyRef<Listed>)
        void Fetch(Board Target, ConstSpan<Player> Owners, AnyRef<Listed> Callback) override;

        /// \see ZyPlugin::Online::Ranking::GetCount(Board)
        UInt32 GetCount(Board Target) const override;

        /// \see ZyPlugin::Online::Ranking::GetName(Board)
        Text GetName(Board Target) const override;

        /// \see ZyPlugin::Online::Ranking::GetOrder(Board)
        Order GetOrder(Board Target) const override;

        /// \see ZyPlugin::Online::Ranking::GetFormat(Board)
        Format GetFormat(Board Target) const override;

    private:

        /// \brief Method that keeps the better of the score sent and the one the player holds.
        static constexpr SInt32 kKeep    = 1;

        /// \brief Method that replaces the score the player holds, whatever it was.
        static constexpr SInt32 kForce   = 2;

        /// \brief Maximum number of numbers a score keeps along with it.
        static constexpr UInt32 kDetails = 64;

        /// \brief Maximum number of players whose places are read at once.
        static constexpr UInt32 kOwners  = 100;

        /// \brief Reads the places the service brought down and hands them to a function.
        ///
        /// \param Answer   The answer of the service, or `nullptr` when it refused.
        /// \param Callback The function to hand the places to.
        void List(ConstPtr<LeaderboardScoresDownloaded> Answer, ConstRef<Listed> Callback) const;

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Dispatcher>      mDispatcher;
        Ptr<ISteamUserStats> mStats;
    };
}