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
#include <Online.Core/Roster.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the player's friends, as Steam's friends interface lists them.
    class Roster final : public Online::Roster
    {
    public:

        /// \brief Constructs the roster of the player the runtime was opened for.
        ///
        /// \param Events   The dispatcher that tells of friends changing and inviting.
        /// \param Listener The handler told of friends changing and inviting.
        Roster(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener);

        /// \see ZyPlugin::Online::Roster::GetFriends()
        ConstSpan<Player> GetFriends() override;

        /// \see ZyPlugin::Online::Roster::GetName(Player)
        Text GetName(Player Friend) const override;

        /// \see ZyPlugin::Online::Roster::GetStatus(Player)
        Status GetStatus(Player Friend) const override;

        /// \see ZyPlugin::Online::Roster::GetLobby(Player)
        Lobby GetLobby(Player Friend) const override;

        /// \see ZyPlugin::Online::Roster::GetAvatar(Player, Scale, Ref<Sequence<Byte>>)
        UInt32 GetAvatar(Player Friend, Scale Size, Ref<Sequence<Byte>> Pixels) const override;

        /// \see ZyPlugin::Online::Roster::SetPresence(Text, Text)
        void SetPresence(Text Key, Text Value) override;

        /// \see ZyPlugin::Online::Roster::GetPresence(Player, Text)
        Text GetPresence(Player Friend, Text Key) const override;

        /// \see ZyPlugin::Online::Roster::Invite(Player, Text)
        void Invite(Player Friend, Text Command) override;

        /// \see ZyPlugin::Online::Roster::Fetch(Player)
        Bool Fetch(Player Other) override;

        /// \see ZyPlugin::Online::Roster::GetRelation(Player)
        Relation GetRelation(Player Other) const override;

        /// \see ZyPlugin::Online::Roster::GetApplication(Player)
        UInt32 GetApplication(Player Friend) const override;

        /// \see ZyPlugin::Online::Roster::ClearPresence()
        void ClearPresence() override;

    private:

        /// \brief Flag that asks the runtime for the friends the player accepted, and nobody else.
        static constexpr SInt32 kImmediate = 0x04;

        /// \brief Mask that takes the application out of the game a friend plays.
        static constexpr UInt64 kGame      = 0x00FFFFFF;

        /// \brief Tells the handler something about a player changed.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnChange(ConstRef<PersonaStateChange> Event);

        /// \brief Tells the handler a player's avatar is there to read.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnAvatar(ConstRef<AvatarImageLoaded> Event);

        /// \brief Tells the handler the player accepted a friend's invitation.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnSummon(ConstRef<GameRichPresenceJoinRequested> Event);

        /// \brief Tells the handler what a player shows about their game changed.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnPresence(ConstRef<FriendRichPresenceUpdate> Event);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<ISteamFriends> mFriends;
        Ptr<ISteamUtils>   mUtils;
        Retainer<Handler>  mListener;
        Sequence<Player>   mList;
    };
}