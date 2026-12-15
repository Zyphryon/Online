// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "SteamMatchmaker.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Matchmaker::Matchmaker(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener)
        : mDispatcher  { Events },
          mMatchmaking { SteamAPI_SteamMatchmaking_v009() },
          mListener    { Listener }
    {
        Events.Listen<LobbyInvite, & Matchmaker::OnInvite>(this);
        Events.Listen<GameLobbyJoinRequested, & Matchmaker::OnRequest>(this);
        Events.Listen<LobbyChatUpdate, & Matchmaker::OnChange>(this);
        Events.Listen<LobbyDataUpdate, & Matchmaker::OnUpdate>(this);
        Events.Listen<LobbyChatMsg, & Matchmaker::OnMessage>(this);
        Events.Listen<LobbyGameCreated, & Matchmaker::OnGame>(this);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Create(Privacy Reach, UInt32 Capacity, AnyRef<Entered> Callback)
    {
        const UInt64 Call = SteamAPI_CreateLobby(mMatchmaking, static_cast<SInt32>(Reach), Capacity);

        mDispatcher.Await<LobbyCreated>(Call, [Callback = Move(Callback)](ConstPtr<LobbyCreated> Answer)
        {
            Callback(Answer && Answer->Code == Result::Success ? Answer->Lobby : 0);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Join(Lobby Room, AnyRef<Entered> Callback)
    {
        const UInt64 Call = SteamAPI_JoinLobby(mMatchmaking, Room);

        mDispatcher.Await<LobbyEnter>(Call, [Callback = Move(Callback)](ConstPtr<LobbyEnter> Answer)
        {
            Callback(Answer && Answer->Response == kJoined ? Answer->Lobby : 0);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Leave(Lobby Room)
    {
        SteamAPI_LeaveLobby(mMatchmaking, Room);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Search(ConstRef<Criteria> Wanted, AnyRef<Found> Callback)
    {
        for (UInt Index = 0; Index < Wanted.Filters.GetSize(); ++Index)
        {
            Apply(Wanted.Filters[Index]);
        }

        SteamAPI_AddRequestLobbyListDistanceFilter(mMatchmaking, static_cast<SInt32>(Wanted.Distance));

        if (Wanted.Slots != 0)
        {
            SteamAPI_AddRequestLobbyListFilterSlotsAvailable(mMatchmaking, static_cast<SInt32>(Wanted.Slots));
        }
        if (Wanted.Limit != 0)
        {
            SteamAPI_AddRequestLobbyListResultCountFilter(mMatchmaking, static_cast<SInt32>(Wanted.Limit));
        }

        const UInt64 Call = SteamAPI_RequestLobbyList(mMatchmaking);

        mDispatcher.Await<LobbyMatchList>(Call, [this, Callback = Move(Callback)](ConstPtr<LobbyMatchList> Answer)
        {
            List(Answer, Callback);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Invite(Lobby Room, Player Friend)
    {
        SteamAPI_InviteUserToLobby(mMatchmaking, Room, Friend);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Send(Lobby Room, ConstSpan<Byte> Message)
    {
        ZY_ASSERT(Message.GetSize() <= kLimit, "A lobby message holds at most 4096 bytes");

        const SInt32 Size = static_cast<SInt32>(Message.GetSize());

        SteamAPI_SendLobbyChatMsg(mMatchmaking, Room, Message.GetData(), Size);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Player Matchmaker::GetOwner(Lobby Room) const
    {
        return SteamAPI_GetLobbyOwner(mMatchmaking, Room);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstSpan<Player> Matchmaker::GetMembers(Lobby Room)
    {
        const SInt32 Count = SteamAPI_GetNumLobbyMembers(mMatchmaking, Room);

        mMembers.Clear();

        for (SInt32 Index = 0; Index < Count; ++Index)
        {
            mMembers.Append(SteamAPI_GetLobbyMemberByIndex(mMatchmaking, Room, Index));
        }
        return mMembers;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::SetCapacity(Lobby Room, UInt32 Capacity)
    {
        SteamAPI_SetLobbyMemberLimit(mMatchmaking, Room, static_cast<SInt32>(Capacity));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Matchmaker::GetCapacity(Lobby Room) const
    {
        return static_cast<UInt32>(SteamAPI_GetLobbyMemberLimit(mMatchmaking, Room));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::SetPrivacy(Lobby Room, Privacy Reach)
    {
        SteamAPI_SetLobbyType(mMatchmaking, Room, static_cast<SInt32>(Reach));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::SetOpen(Lobby Room, Bool Open)
    {
        SteamAPI_SetLobbyJoinable(mMatchmaking, Room, Open);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::SetData(Lobby Room, Text Key, Text Value)
    {
        SteamAPI_SetLobbyData(mMatchmaking, Room, Label(Key).GetData(), Str(Value).GetData());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Text Matchmaker::GetData(Lobby Room, Text Key) const
    {
        return StrConvert(SteamAPI_GetLobbyData(mMatchmaking, Room, Label(Key).GetData()));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::SetTrait(Lobby Room, Text Key, Text Value)
    {
        SteamAPI_SetLobbyMemberData(mMatchmaking, Room, Label(Key).GetData(), Str(Value).GetData());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Text Matchmaker::GetTrait(Lobby Room, Player Member, Text Key) const
    {
        return StrConvert(
            SteamAPI_GetLobbyMemberData(mMatchmaking, Room, Member, Label(Key).GetData()));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Matchmaker::Refresh(Lobby Room)
    {
        return SteamAPI_RequestLobbyData(mMatchmaking, Room);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstSpan<Matchmaker::Pair> Matchmaker::GetEntries(Lobby Room)
    {
        const SInt32 Count = SteamAPI_GetLobbyDataCount(mMatchmaking, Room);

        mEntries.Clear();

        for (SInt32 Index = 0; Index < Count; ++Index)
        {
            Array<Char, kKey>   Key;
            Array<Char, kValue> Value;

            if (SteamAPI_GetLobbyDataByIndex(mMatchmaking, Room, Index, Key.GetData(), kKey, Value.GetData(), kValue))
            {
                mEntries.Append(StrConvert(Key.GetData()), StrConvert(Value.GetData()));
            }
        }
        return mEntries;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Erase(Lobby Room, Text Key)
    {
        SteamAPI_DeleteLobbyData(mMatchmaking, Room, Label(Key).GetData());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::SetOwner(Lobby Room, Player Member)
    {
        SteamAPI_SetLobbyOwner(mMatchmaking, Room, Member);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::SetHost(Lobby Room, Player Host, UInt32 Address, UInt16 Port)
    {
        SteamAPI_SetLobbyGameServer(mMatchmaking, Room, Address, Port, Host);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Player Matchmaker::GetHost(Lobby Room, Ref<UInt32> Address, Ref<UInt16> Port) const
    {
        UInt64 Host = 0;

        SteamAPI_GetLobbyGameServer(mMatchmaking, Room, AddressOf(Address), AddressOf(Port), AddressOf(Host));
        return Host;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::Apply(ConstRef<Filter> Wanted) const
    {
        // The runtime numbers the comparisons from -2, in another order than the rules are listed in.
        static constexpr Array kRules = { 0, 3, -1, -2, 1, 2, };

        const Label  Key(Wanted.Key);
        UInt         Cursor = 0;
        const SInt32 Number = StrExtractNumber<10, SInt32>(Wanted.Value, Cursor);

        if (Wanted.Rule == Compare::Near)
        {
            SteamAPI_AddRequestLobbyListNearValueFilter(mMatchmaking, Key.GetData(), Number);
        }
        else if (Wanted.Numeric)
        {
            SteamAPI_AddRequestLobbyListNumericalFilter(
                mMatchmaking, Key.GetData(), Number, kRules[static_cast<UInt>(Wanted.Rule)]);
        }
        else
        {
            SteamAPI_AddRequestLobbyListStringFilter(
                mMatchmaking, Key.GetData(), Str(Wanted.Value).GetData(), kRules[static_cast<UInt>(Wanted.Rule)]);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::List(ConstPtr<LobbyMatchList> Answer, ConstRef<Found> Callback) const
    {
        Sequence<Lobby> Rooms;

        for (UInt32 Index = 0; Answer && Index < Answer->Count; ++Index)
        {
            Rooms.Append(SteamAPI_GetLobbyByIndex(mMatchmaking, static_cast<SInt32>(Index)));
        }
        Callback(Rooms);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::OnInvite(ConstRef<LobbyInvite> Event)
    {
        mListener->OnLobbyInvite(Event.Lobby, Event.Friend);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::OnRequest(ConstRef<GameLobbyJoinRequested> Event)
    {
        mListener->OnLobbyRequest(Event.Lobby.Value, Event.Friend.Value);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::OnChange(ConstRef<LobbyChatUpdate> Event)
    {
        if (Event.Change & kArrived)
        {
            mListener->OnLobbyEnter(Event.Lobby, Event.Changed);
        }
        else
        {
            mListener->OnLobbyLeave(Event.Lobby, Event.Changed);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::OnUpdate(ConstRef<LobbyDataUpdate> Event)
    {
        if (Event.Success)
        {
            mListener->OnLobbyUpdate(Event.Lobby, Event.Member != Event.Lobby ? Event.Member : 0);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::OnMessage(ConstRef<LobbyChatMsg> Event)
    {
        Array<Byte, kLimit> Message;
        UInt64              Member = 0;
        SInt32              Kind   = 0;

        const SInt32 Size = SteamAPI_GetLobbyChatEntry(
            mMatchmaking, Event.Lobby, Event.Entry, AddressOf(Member), Message.GetData(), kLimit, AddressOf(Kind));

        if (Kind == kChat)
        {
            mListener->OnLobbyMessage(Event.Lobby, Member, ConstSpan(Message.GetData(), static_cast<UInt>(Size)));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Matchmaker::OnGame(ConstRef<LobbyGameCreated> Event)
    {
        mListener->OnLobbyGame(Event.Lobby, Event.Host, Event.Address, Event.Port);
    }
}