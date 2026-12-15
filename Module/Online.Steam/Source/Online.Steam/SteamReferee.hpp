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
#include <Online.Core/Referee.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the achievements and statistics of a server's guests, as Steam's game server stats hold them.
    class Referee final : public Online::Referee
    {
    public:

        /// \brief Constructs the referee of the game server the runtime was opened as.
        ///
        /// \param Events The dispatcher that brings the answers of the service.
        explicit Referee(Ref<Dispatcher> Events);

        /// \see ZyPlugin::Online::Referee::Load(Player, AnyRef<Reply>)
        void Load(Player Guest, AnyRef<Reply> Callback) override;

        /// \see ZyPlugin::Online::Referee::IsUnlocked(Player, Text)
        Bool IsUnlocked(Player Guest, Text Name) const override;

        /// \see ZyPlugin::Online::Referee::Unlock(Player, Text)
        void Unlock(Player Guest, Text Name) override;

        /// \see ZyPlugin::Online::Referee::Lock(Player, Text)
        void Lock(Player Guest, Text Name) override;

        /// \see ZyPlugin::Online::Referee::SetInteger(Player, Text, SInt32)
        void SetInteger(Player Guest, Text Name, SInt32 Value) override;

        /// \see ZyPlugin::Online::Referee::GetInteger(Player, Text)
        SInt32 GetInteger(Player Guest, Text Name) const override;

        /// \see ZyPlugin::Online::Referee::SetReal(Player, Text, Real32)
        void SetReal(Player Guest, Text Name, Real32 Value) override;

        /// \see ZyPlugin::Online::Referee::GetReal(Player, Text)
        Real32 GetReal(Player Guest, Text Name) const override;

        /// \see ZyPlugin::Online::Referee::Store(Player, AnyRef<Reply>)
        void Store(Player Guest, AnyRef<Reply> Callback) override;

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Dispatcher>            mDispatcher;
        Ptr<ISteamGameServerStats> mStats;
    };
}