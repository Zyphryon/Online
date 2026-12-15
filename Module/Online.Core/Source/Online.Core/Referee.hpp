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
    /// \brief Represents the achievements and statistics of a server's guests, which the server reads and changes.
    class Referee
    {
    public:

        /// \brief The function told whether the service did as asked, on the thread that polls the server.
        using Reply = Delegate<void(Bool)>;

    public:

        /// \brief Destroys the referee.
        virtual ~Referee() = default;

        /// \brief Brings a guest's achievements and statistics down, which every other call needs done first.
        ///
        /// \param Guest    The guest to read, trusted some seconds before, as a load asked sooner stays refused.
        /// \param Callback The function told on a later poll whether they are there to read and change.
        virtual void Load(Player Guest, AnyRef<Reply> Callback) = 0;

        /// \brief Checks whether a guest earned an achievement.
        ///
        /// \param Guest The guest to ask about, whose progress was loaded.
        /// \param Name  The name the application gave the achievement on the service.
        /// \return `true` when the achievement is earned, `false` when it is not or the progress is not loaded.
        virtual Bool IsUnlocked(Player Guest, Text Name) const = 0;

        /// \brief Gives a guest an achievement, which the service shows once it is stored.
        ///
        /// \param Guest The guest to give it to, whose progress was loaded.
        /// \param Name  The name the application gave the achievement on the service.
        virtual void Unlock(Player Guest, Text Name) = 0;

        /// \brief Takes an achievement back from a guest.
        ///
        /// \param Guest The guest to take it from, whose progress was loaded.
        /// \param Name  The name the application gave the achievement on the service.
        virtual void Lock(Player Guest, Text Name) = 0;

        /// \brief Sets a statistic of a guest kept as a whole number.
        ///
        /// \param Guest The guest to change, whose progress was loaded.
        /// \param Name  The name the application gave the statistic on the service.
        /// \param Value The value to set.
        virtual void SetInteger(Player Guest, Text Name, SInt32 Value) = 0;

        /// \brief Gets a statistic of a guest kept as a whole number.
        ///
        /// \param Guest The guest to ask about, whose progress was loaded.
        /// \param Name  The name the application gave the statistic on the service.
        /// \return The value, or 0 when the progress is not loaded.
        virtual SInt32 GetInteger(Player Guest, Text Name) const = 0;

        /// \brief Sets a statistic of a guest kept as a real.
        ///
        /// \param Guest The guest to change, whose progress was loaded.
        /// \param Name  The name the application gave the statistic on the service.
        /// \param Value The value to set.
        virtual void SetReal(Player Guest, Text Name, Real32 Value) = 0;

        /// \brief Gets a statistic of a guest kept as a real.
        ///
        /// \param Guest The guest to ask about, whose progress was loaded.
        /// \param Name  The name the application gave the statistic on the service.
        /// \return The value, or 0 when the progress is not loaded.
        virtual Real32 GetReal(Player Guest, Text Name) const = 0;

        /// \brief Sends every change made to a guest since the last store to the service.
        ///
        /// \param Guest    The guest whose changes to send.
        /// \param Callback The function told the outcome on a later poll, or nothing to drop it.
        virtual void Store(Player Guest, AnyRef<Reply> Callback) = 0;
    };
}