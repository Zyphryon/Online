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
    /// \brief Represents the player's achievements and statistics, changed at once and kept by the service on store.
    class Progress
    {
    public:

        /// \brief The function told whether the service kept what was stored, on the thread that polls the service.
        using Reply = Delegate<void(Bool)>;

        /// \brief Represents one achievement of the application, as the player sees it.
        struct Achievement final
        {
            /// The name the application gave the achievement on the service.
            Str    Name;

            /// The title shown to the player, in their language.
            Str    Title;

            /// The description shown to the player, in their language.
            Str    Description;

            /// `true` when the achievement is kept secret until it is earned, `false` otherwise.
            Bool   Hidden   = false;

            /// `true` when the player earned the achievement, `false` otherwise.
            Bool   Unlocked = false;

            /// The time the player earned the achievement in seconds since 1970, or 0 when they have not.
            SInt64 Time     = 0;

            /// The share of all players that earned the achievement, from 0 to 100, or 0 until the shares are surveyed.
            Real32 Share    = 0.0f;
        };

    public:

        /// \brief Destroys the progress.
        virtual ~Progress() = default;

        /// \brief Checks whether the player earned an achievement.
        ///
        /// \param Name The name the application gave the achievement on the service.
        /// \return `true` when the achievement is earned, `false` when it is not or the service knows none by the name.
        virtual Bool IsUnlocked(Text Name) const = 0;

        /// \brief Gives the player an achievement, which the service shows once it is stored.
        ///
        /// \param Name The name the application gave the achievement on the service.
        virtual void Unlock(Text Name) = 0;

        /// \brief Takes an achievement back from the player.
        ///
        /// \param Name The name the application gave the achievement on the service.
        virtual void Lock(Text Name) = 0;

        /// \brief Shows the player how far along an achievement they are, without giving it.
        ///
        /// \param Name    The name the application gave the achievement on the service.
        /// \param Current The steps the player has made, fewer than the steps it takes.
        /// \param Maximum The steps the achievement takes.
        virtual void Indicate(Text Name, UInt32 Current, UInt32 Maximum) = 0;

        /// \brief Sets a statistic kept as a whole number.
        ///
        /// \param Name  The name the application gave the statistic on the service.
        /// \param Value The value to set.
        virtual void SetInteger(Text Name, SInt32 Value) = 0;

        /// \brief Gets a statistic kept as a whole number.
        ///
        /// \param Name The name the application gave the statistic on the service.
        /// \return The value, or 0 when the service knows no whole statistic by the name.
        virtual SInt32 GetInteger(Text Name) const = 0;

        /// \brief Sets a statistic kept as a real.
        ///
        /// \param Name  The name the application gave the statistic on the service.
        /// \param Value The value to set.
        virtual void SetReal(Text Name, Real32 Value) = 0;

        /// \brief Gets a statistic kept as a real.
        ///
        /// \param Name The name the application gave the statistic on the service.
        /// \return The value, or 0 when the service knows no real statistic by the name.
        virtual Real32 GetReal(Text Name) const = 0;

        /// \brief Sends every change made since the last store to the service.
        ///
        /// \param Callback The function told the outcome on a later poll, or nothing to drop it.
        virtual void Store(AnyRef<Reply> Callback) = 0;

        /// \brief Sets every statistic back to its default, on the service as well.
        ///
        /// \param Achievements `true` to take every achievement back too, `false` to keep them.
        virtual void Reset(Bool Achievements) = 0;

        /// \brief Gets every achievement of the application.
        ///
        /// \return The achievements, which live until the next call.
        virtual ConstSpan<Achievement> GetAchievements() = 0;

        /// \brief Reads the icon of an achievement, which \ref Handler::OnIcon tells of once it is there to read.
        ///
        /// \param Name   The name the application gave the achievement on the service.
        /// \param Pixels Receives the pixels row by row, four bytes each as red, green, blue and alpha.
        /// \return The number of pixels a side, or 0 while the service has not brought the icon down.
        virtual UInt32 GetIcon(Text Name, Ref<Sequence<Byte>> Pixels) const = 0;

        /// \brief Gets the steps an achievement counts between, when it is earned by progress.
        ///
        /// \param Name    The name the application gave the achievement on the service.
        /// \param Minimum Receives the count the achievement starts at.
        /// \param Maximum Receives the count the achievement is earned at.
        /// \return `true` when the achievement is earned by progress, `false` otherwise.
        virtual Bool GetRange(Text Name, Ref<Real32> Minimum, Ref<Real32> Maximum) const = 0;

        /// \brief Brings another player's achievements and statistics down to read.
        ///
        /// \param Other    The player to read.
        /// \param Callback The function told on a later poll whether they are there to read.
        virtual void Load(Player Other, AnyRef<Reply> Callback) = 0;

        /// \brief Checks whether another player earned an achievement.
        ///
        /// \param Other The player to ask about, whose progress was loaded.
        /// \param Name  The name the application gave the achievement on the service.
        /// \return `true` when the achievement is earned, `false` when it is not or the progress is not loaded.
        virtual Bool IsUnlocked(Player Other, Text Name) const = 0;

        /// \brief Gets a statistic of another player kept as a whole number.
        ///
        /// \param Other The player to ask about, whose progress was loaded.
        /// \param Name  The name the application gave the statistic on the service.
        /// \return The value, or 0 when the progress is not loaded.
        virtual SInt32 GetInteger(Player Other, Text Name) const = 0;

        /// \brief Gets a statistic of another player kept as a real.
        ///
        /// \param Other The player to ask about, whose progress was loaded.
        /// \param Name  The name the application gave the statistic on the service.
        /// \return The value, or 0 when the progress is not loaded.
        virtual Real32 GetReal(Player Other, Text Name) const = 0;

        /// \brief Brings down the share of all players behind each achievement, which the achievements then hold.
        ///
        /// \param Callback The function told on a later poll whether the shares are there to read.
        virtual void Survey(AnyRef<Reply> Callback) = 0;
    };
}