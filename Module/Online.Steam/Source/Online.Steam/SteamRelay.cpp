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

#include "SteamRelay.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Relay::Relay(Ref<Dispatcher> Events, Bool Hosted, ConstRetainer<Handler> Listener)
        : mSockets  { nullptr },
          mMessages { nullptr },
          mUtils    { SteamAPI_SteamNetworkingUtils_SteamAPI_v004() },
          mListener { Listener },
          mGroup    { 0 },
          mSocket   { 0 }
    {
        if (Hosted)
        {
            mSockets  = SteamAPI_SteamGameServerNetworkingSockets_SteamAPI_v013();
            mMessages = SteamAPI_SteamGameServerNetworkingMessages_SteamAPI_v002();
        }
        else
        {
            mSockets  = SteamAPI_SteamNetworkingSockets_SteamAPI_v013();
            mMessages = SteamAPI_SteamNetworkingMessages_SteamAPI_v002();
        }
        mGroup = SteamAPI_CreatePollGroup(mSockets);

        Events.Listen<NetConnectionStatusChanged, & Relay::OnStatus>(this);
        Events.Listen<MessagesSessionRequest, & Relay::OnKnock>(this);
        Events.Listen<MessagesSessionFailed, & Relay::OnFail>(this);

        // The route to the relays takes a moment to find, so it is looked for before the first peer needs it.
        SteamAPI_InitRelayNetworkAccess(mUtils);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::Poll()
    {
        Array<Ptr<NetworkingMessage>, kBatch> Messages;

        for (SInt32 Count = kBatch; Count == kBatch; )
        {
            Count = SteamAPI_ReceiveMessagesOnPollGroup(mSockets, mGroup, Messages.GetData(), kBatch);

            for (SInt32 Index = 0; Index < Count; ++Index)
            {
                const Ptr<NetworkingMessage> Message = Messages[static_cast<UInt>(Index)];
                const ConstPtr<Byte>         Data    = static_cast<ConstPtr<Byte>>(Message->Data);

                mListener->OnMessage(Message->Connection, ConstSpan(Data, static_cast<UInt>(Message->Size)));

                SteamAPI_SteamNetworkingMessage_t_Release(Message);
            }
        }

        for (SInt32 Count = kBatch; Count == kBatch; )
        {
            Count = SteamAPI_ReceiveMessagesOnChannel(mMessages, 0, Messages.GetData(), kBatch);

            for (SInt32 Index = 0; Index < Count; ++Index)
            {
                const Ptr<NetworkingMessage> Message = Messages[static_cast<UInt>(Index)];
                const ConstPtr<Byte>         Data    = static_cast<ConstPtr<Byte>>(Message->Data);

                mListener->OnPost(Message->Peer.Player, ConstSpan(Data, static_cast<UInt>(Message->Size)));

                SteamAPI_SteamNetworkingMessage_t_Release(Message);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Relay::Listen(UInt32 Port)
    {
        ZY_ASSERT(mSocket == 0, "The relay accepts on a port already");

        mSocket = SteamAPI_CreateListenSocketP2P(mSockets, static_cast<SInt32>(Port), 0, nullptr);
        return mSocket != 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::Shut()
    {
        SteamAPI_CloseListenSocket(mSockets, mSocket);

        mSocket = 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Link Relay::Connect(Player Remote, UInt32 Port)
    {
        const NetworkingIdentity Identity = Identify(Remote);

        return SteamAPI_ConnectP2P(mSockets, AddressOf(Identity), static_cast<SInt32>(Port), 0, nullptr);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::Close(Link Peer)
    {
        SteamAPI_CloseConnection(mSockets, Peer, 0, nullptr, true);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Relay::Send(Link Peer, Bool Reliable, ConstSpan<Byte> Message)
    {
        const UInt32 Size  = static_cast<UInt32>(Message.GetSize());
        const SInt32 Flags = (Reliable ? kReliable : 0);

        return SteamAPI_SendMessageToConnection(
            mSockets, Peer, Message.GetData(), Size, Flags, nullptr) == Result::Success;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::Flush(Link Peer)
    {
        SteamAPI_FlushMessagesOnConnection(mSockets, Peer);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Relay::GetQuality(Link Peer, Ref<Quality> Output) const
    {
        ConnectionStatus Status;

        if (SteamAPI_GetConnectionRealTimeStatus(mSockets, Peer, AddressOf(Status), 0, nullptr) != Result::Success)
        {
            return false;
        }

        Output.Latency  = static_cast<UInt32>(Status.Latency);
        Output.Delivery = (Status.Local < Status.Remote ? Status.Local : Status.Remote);
        Output.Pending  = static_cast<UInt32>(Status.Unreliable + Status.Reliable);
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Relay::IsReady() const
    {
        return SteamAPI_GetRelayNetworkStatus(mUtils, nullptr) == kCurrent;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Relay::Post(Player Remote, Bool Reliable, ConstSpan<Byte> Message)
    {
        const NetworkingIdentity Identity = Identify(Remote);
        const UInt32             Size     = static_cast<UInt32>(Message.GetSize());
        const SInt32             Flags    = (Reliable ? kReliable : 0) | kRestart;

        return SteamAPI_SendMessageToUser(
            mMessages, AddressOf(Identity), Message.GetData(), Size, Flags, 0) == Result::Success;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::Part(Player Remote)
    {
        const NetworkingIdentity Identity = Identify(Remote);

        SteamAPI_CloseSessionWithUser(mMessages, AddressOf(Identity));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::OnStatus(ConstRef<NetConnectionStatusChanged> Event)
    {
        const UInt32 Peer = Event.Connection;

        switch (Event.Info.State)
        {
        case ConnectionState::Connecting:
            // Only a peer that reached for the listener waits to be accepted.
            if (Event.Info.Listener != 0)
            {
                if (SteamAPI_AcceptConnection(mSockets, Peer) != Result::Success)
                {
                    SteamAPI_CloseConnection(mSockets, Peer, 0, nullptr, false);
                }
            }
            break;
        case ConnectionState::Connected:
            SteamAPI_SetConnectionPollGroup(mSockets, Peer, mGroup);

            mListener->OnConnect(Peer, Event.Info.Identity.Player);
            break;
        case ConnectionState::Closed:
        case ConnectionState::Broken:
            // A peer that never opened is told of only to the side that reached for it.
            if (Event.Previous == ConnectionState::Connected || Event.Info.Listener == 0)
            {
                mListener->OnDisconnect(Peer, Event.Info.State == ConnectionState::Broken);
            }
            SteamAPI_CloseConnection(mSockets, Peer, 0, nullptr, false);
            break;
        default:
            break;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::OnKnock(ConstRef<MessagesSessionRequest> Event)
    {
        if (mListener->OnKnock(Event.Remote.Player))
        {
            SteamAPI_AcceptSessionWithUser(mMessages, AddressOf(Event.Remote));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Relay::OnFail(ConstRef<MessagesSessionFailed> Event)
    {
        mListener->OnPart(Event.Info.Identity.Player);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    NetworkingIdentity Relay::Identify(Player Remote)
    {
        NetworkingIdentity Identity;
        Identity.Type   = kPlayer;
        Identity.Size   = sizeof(Player);
        Identity.Player = Remote;
        return Identity;
    }
}