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
#include <Online.Core/Progress.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the player's achievements and statistics, as Steam's user stats interface keeps them.
    class Progress final : public Online::Progress
    {
    public:

        /// \brief Constructs the progress of the player the runtime was opened for.
        ///
        /// \param Events   The dispatcher that brings the answers of the service.
        /// \param Listener The handler told of the progress arriving and of icons that are there to read.
        Progress(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener);

        /// \see ZyPlugin::Online::Progress::IsUnlocked(Text)
        Bool IsUnlocked(Text Name) const override;

        /// \see ZyPlugin::Online::Progress::Unlock(Text)
        void Unlock(Text Name) override;

        /// \see ZyPlugin::Online::Progress::Lock(Text)
        void Lock(Text Name) override;

        /// \see ZyPlugin::Online::Progress::Indicate(Text, UInt32, UInt32)
        void Indicate(Text Name, UInt32 Current, UInt32 Maximum) override;

        /// \see ZyPlugin::Online::Progress::SetInteger(Text, SInt32)
        void SetInteger(Text Name, SInt32 Value) override;

        /// \see ZyPlugin::Online::Progress::GetInteger(Text)
        SInt32 GetInteger(Text Name) const override;

        /// \see ZyPlugin::Online::Progress::SetReal(Text, Real32)
        void SetReal(Text Name, Real32 Value) override;

        /// \see ZyPlugin::Online::Progress::GetReal(Text)
        Real32 GetReal(Text Name) const override;

        /// \see ZyPlugin::Online::Progress::Store(AnyRef<Reply>)
        void Store(AnyRef<Reply> Callback) override;

        /// \see ZyPlugin::Online::Progress::Reset(Bool)
        void Reset(Bool Achievements) override;

        /// \see ZyPlugin::Online::Progress::GetAchievements()
        ConstSpan<Achievement> GetAchievements() override;

        /// \see ZyPlugin::Online::Progress::GetIcon(Text, Ref<Sequence<Byte>>)
        UInt32 GetIcon(Text Name, Ref<Sequence<Byte>> Pixels) const override;

        /// \see ZyPlugin::Online::Progress::GetRange(Text, Ref<Real32>, Ref<Real32>)
        Bool GetRange(Text Name, Ref<Real32> Minimum, Ref<Real32> Maximum) const override;

        /// \see ZyPlugin::Online::Progress::Load(Player, AnyRef<Reply>)
        void Load(Player Other, AnyRef<Reply> Callback) override;

        /// \see ZyPlugin::Online::Progress::IsUnlocked(Player, Text)
        Bool IsUnlocked(Player Other, Text Name) const override;

        /// \see ZyPlugin::Online::Progress::GetInteger(Player, Text)
        SInt32 GetInteger(Player Other, Text Name) const override;

        /// \see ZyPlugin::Online::Progress::GetReal(Player, Text)
        Real32 GetReal(Player Other, Text Name) const override;

        /// \see ZyPlugin::Online::Progress::Survey(AnyRef<Reply>)
        void Survey(AnyRef<Reply> Callback) override;

    private:

        /// \brief Tells the handler the player's achievements and statistics arrived.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnReceive(ConstRef<UserStatsReceived> Event);

        /// \brief Tells the function that stored longest ago whether the service kept it.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnStore(ConstRef<UserStatsStored> Event);

        /// \brief Tells the handler the icon of an achievement is there to read.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnIcon(ConstRef<UserAchievementIconFetched> Event);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Dispatcher>       mDispatcher;
        Ptr<ISteamUserStats>  mStats;
        Ptr<ISteamUtils>      mUtils;
        Retainer<Handler>     mListener;
        Sequence<Reply>       mReplies;
        Sequence<Achievement> mAchievements;
    };
}