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

#include "Catalog.hpp"
#include "Cloud.hpp"
#include "Inventory.hpp"
#include "Matchmaker.hpp"
#include "Passport.hpp"
#include "Progress.hpp"
#include "Ranking.hpp"
#include "Relay.hpp"
#include "Roster.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online
{
    /// \brief Represents the player's session with an online service, which answers on a later poll and never blocks.
    class Service
    {
    public:

        /// \brief Closes the session, dropping the answers nobody polled for.
        virtual ~Service() = default;

        /// \brief Hands every answer and event that arrived since the last call to the function waiting for it.
        virtual void Poll() = 0;

        /// \brief Gets who the player is to the service.
        ///
        /// \return The player the session belongs to.
        virtual Player GetPlayer() const = 0;

        /// \brief Gets the name the player goes by.
        ///
        /// \return The name, which lives until the next call.
        virtual Text GetName() const = 0;

        /// \brief Gets the application the session was opened for.
        ///
        /// \return The application, as the service numbers it.
        virtual UInt32 GetApplication() const = 0;

        /// \brief Gets the language the player chose for the game.
        ///
        /// \return The language as the service names it, such as `english`, which lives until the next call.
        virtual Text GetLanguage() const = 0;

        /// \brief Gets the time by the service's clock, which the player cannot set.
        ///
        /// \return The time in seconds since 1970.
        virtual SInt64 GetTime() const = 0;

        /// \brief Checks whether the service can be reached.
        ///
        /// \return `true` while the service answers, `false` while the player is offline.
        virtual Bool IsOnline() const = 0;

        /// \brief Gets what of the application the player owns.
        ///
        /// \return The catalog, which lives as long as the session.
        virtual Ref<Catalog> GetCatalog() = 0;

        /// \brief Gets the friends of the player.
        ///
        /// \return The roster, which lives as long as the session.
        virtual Ref<Roster> GetRoster() = 0;

        /// \brief Gets the player's achievements and statistics.
        ///
        /// \return The progress, which lives as long as the session.
        virtual Ref<Progress> GetProgress() = 0;

        /// \brief Gets the leaderboards of the application.
        ///
        /// \return The ranking, which lives as long as the session.
        virtual Ref<Ranking> GetRanking() = 0;

        /// \brief Gets the files the service keeps for the player.
        ///
        /// \return The cloud, which lives as long as the session.
        virtual Ref<Cloud> GetCloud() = 0;

        /// \brief Gets the items the service keeps for the player.
        ///
        /// \return The inventory, which lives as long as the session.
        virtual Ref<Inventory> GetInventory() = 0;

        /// \brief Gets the proof of who the player is.
        ///
        /// \return The passport, which lives as long as the session.
        virtual Ref<Passport> GetPassport() = 0;

        /// \brief Gets the lobbies of the application.
        ///
        /// \return The matchmaker, which lives as long as the session.
        virtual Ref<Matchmaker> GetMatchmaker() = 0;

        /// \brief Gets the relay the player reaches other machines through.
        ///
        /// \return The relay, which lives as long as the session.
        virtual Ref<Relay> GetRelay() = 0;
    };
}