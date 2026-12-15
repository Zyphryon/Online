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
#include <Online.Core/Matchmaker.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the lobbies of the application, as Steam's matchmaking interface keeps them.
    class Matchmaker final : public Online::Matchmaker
    {
    public:

        /// \brief Constructs the matchmaker of the application the runtime was opened for.
        ///
        /// \param Events   The dispatcher that brings the answers of the service and tells of lobbies changing.
        /// \param Listener The handler told of lobbies changing.
        Matchmaker(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener);

        /// \see ZyPlugin::Online::Matchmaker::Create(Privacy, UInt32, AnyRef<Entered>)
        void Create(Privacy Reach, UInt32 Capacity, AnyRef<Entered> Callback) override;

        /// \see ZyPlugin::Online::Matchmaker::Join(Lobby, AnyRef<Entered>)
        void Join(Lobby Room, AnyRef<Entered> Callback) override;

        /// \see ZyPlugin::Online::Matchmaker::Leave(Lobby)
        void Leave(Lobby Room) override;

        /// \see ZyPlugin::Online::Matchmaker::Search(ConstRef<Criteria>, AnyRef<Found>)
        void Search(ConstRef<Criteria> Wanted, AnyRef<Found> Callback) override;

        /// \see ZyPlugin::Online::Matchmaker::Invite(Lobby, Player)
        void Invite(Lobby Room, Player Friend) override;

        /// \see ZyPlugin::Online::Matchmaker::Send(Lobby, ConstSpan<Byte>)
        void Send(Lobby Room, ConstSpan<Byte> Message) override;

        /// \see ZyPlugin::Online::Matchmaker::GetOwner(Lobby)
        Player GetOwner(Lobby Room) const override;

        /// \see ZyPlugin::Online::Matchmaker::GetMembers(Lobby)
        ConstSpan<Player> GetMembers(Lobby Room) override;

        /// \see ZyPlugin::Online::Matchmaker::SetCapacity(Lobby, UInt32)
        void SetCapacity(Lobby Room, UInt32 Capacity) override;

        /// \see ZyPlugin::Online::Matchmaker::GetCapacity(Lobby)
        UInt32 GetCapacity(Lobby Room) const override;

        /// \see ZyPlugin::Online::Matchmaker::SetPrivacy(Lobby, Privacy)
        void SetPrivacy(Lobby Room, Privacy Reach) override;

        /// \see ZyPlugin::Online::Matchmaker::SetOpen(Lobby, Bool)
        void SetOpen(Lobby Room, Bool Open) override;

        /// \see ZyPlugin::Online::Matchmaker::SetData(Lobby, Text, Text)
        void SetData(Lobby Room, Text Key, Text Value) override;

        /// \see ZyPlugin::Online::Matchmaker::GetData(Lobby, Text)
        Text GetData(Lobby Room, Text Key) const override;

        /// \see ZyPlugin::Online::Matchmaker::SetTrait(Lobby, Text, Text)
        void SetTrait(Lobby Room, Text Key, Text Value) override;

        /// \see ZyPlugin::Online::Matchmaker::GetTrait(Lobby, Player, Text)
        Text GetTrait(Lobby Room, Player Member, Text Key) const override;

        /// \see ZyPlugin::Online::Matchmaker::Refresh(Lobby)
        Bool Refresh(Lobby Room) override;

        /// \see ZyPlugin::Online::Matchmaker::GetEntries(Lobby)
        ConstSpan<Pair> GetEntries(Lobby Room) override;

        /// \see ZyPlugin::Online::Matchmaker::Erase(Lobby, Text)
        void Erase(Lobby Room, Text Key) override;

        /// \see ZyPlugin::Online::Matchmaker::SetOwner(Lobby, Player)
        void SetOwner(Lobby Room, Player Member) override;

        /// \see ZyPlugin::Online::Matchmaker::SetHost(Lobby, Player, UInt32, UInt16)
        void SetHost(Lobby Room, Player Host, UInt32 Address, UInt16 Port) override;

        /// \see ZyPlugin::Online::Matchmaker::GetHost(Lobby, Ref<UInt32>, Ref<UInt16>)
        Player GetHost(Lobby Room, Ref<UInt32> Address, Ref<UInt16> Port) const override;

    private:

        /// \brief Maximum number of bytes a lobby message holds.
        static constexpr SInt32 kLimit   = 4096;

        /// \brief Response that says the player is in the lobby they asked to join.
        static constexpr UInt32 kJoined  = 1;

        /// \brief Flag that says a member entered a lobby, every other one saying they left.
        static constexpr UInt32 kArrived = 0x01;

        /// \brief Kind of lobby entry that holds a message a member sent.
        static constexpr SInt32 kChat    = 1;

        /// \brief Maximum number of characters the key of a lobby's data is read in.
        static constexpr SInt32 kKey     = 256;

        /// \brief Maximum number of characters the value of a lobby's data is read in.
        static constexpr SInt32 kValue   = 8192;

        /// \brief Asks the search about to run for one thing of the lobbies it finds.
        ///
        /// \param Wanted The thing a lobby's data must say.
        void Apply(ConstRef<Filter> Wanted) const;

        /// \brief Reads the lobbies a search matched and hands them to a function.
        ///
        /// \param Answer   The answer of the service, or `nullptr` when it refused.
        /// \param Callback The function to hand the lobbies to.
        void List(ConstPtr<LobbyMatchList> Answer, ConstRef<Found> Callback) const;

        /// \brief Tells the handler a friend invited the player to a lobby.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnInvite(ConstRef<LobbyInvite> Event);

        /// \brief Tells the handler the player asked to join a friend's lobby.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnRequest(ConstRef<GameLobbyJoinRequested> Event);

        /// \brief Tells the handler a member entered or left a lobby.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnChange(ConstRef<LobbyChatUpdate> Event);

        /// \brief Tells the handler the data of a lobby or of a member changed.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnUpdate(ConstRef<LobbyDataUpdate> Event);

        /// \brief Reads a message sent to a lobby and hands it to the handler.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnMessage(ConstRef<LobbyChatMsg> Event);

        /// \brief Tells the handler where the game of a lobby is played.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnGame(ConstRef<LobbyGameCreated> Event);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Dispatcher>        mDispatcher;
        Ptr<ISteamMatchmaking> mMatchmaking;
        Retainer<Handler>      mListener;
        Sequence<Player>       mMembers;
        Sequence<Pair>         mEntries;
    };
}