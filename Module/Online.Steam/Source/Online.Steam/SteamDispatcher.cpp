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

#include "SteamDispatcher.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Dispatcher::Dispatcher(SInt32 Pipe)
        : mPipe { Pipe }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dispatcher::Poll()
    {
        // A call the runtime refused has no answer coming, so the one waiting is told here.
        const Sequence<Reply> Refused = Move(mRefused);

        for (UInt Index = 0; Index < Refused.GetSize(); ++Index)
        {
            Refused[Index](nullptr);
        }

        SteamAPI_ManualDispatch_RunFrame(mPipe);

        for (CallbackMsg Message; SteamAPI_ManualDispatch_GetNextCallback(mPipe, AddressOf(Message)); )
        {
            if (Message.Callback == CallCompleted::kCallback)
            {
                Complete(* reinterpret_cast<ConstPtr<CallCompleted>>(Message.Data));
            }
            else if (const ConstPtr<Listener> Target = mListeners.Find(Message.Callback))
            {
                (* Target)(ConstSpan(Message.Data, static_cast<UInt>(Message.Size)));
            }
            SteamAPI_ManualDispatch_FreeLastCallback(mPipe);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dispatcher::Expect(UInt64 Call, SInt32 Callback, UInt32 Size, AnyRef<Reply> Function)
    {
        if (Call != 0)
        {
            mWaiters.Assign(Call, Waiter(Callback, Size, Move(Function)));
        }
        else
        {
            mRefused.Append(Move(Function));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dispatcher::Complete(ConstRef<CallCompleted> Event)
    {
        if (Waiter Target; mWaiters.Extract(Event.Call, Target))
        {
            ZY_ASSERT(Event.Size == Target.Size, "The runtime lays the answer out another way");

            Bool Failed = true;
            mScratch.Expand(Event.Size);

            const Bool Fetched = SteamAPI_ManualDispatch_GetAPICallResult(
                mPipe, Event.Call, mScratch.GetData(), Event.Size, Target.Callback, AddressOf(Failed));

            if (Fetched && !Failed)
            {
                Target.Function(mScratch.GetData());
            }
            else
            {
                Target.Function(nullptr);
            }
        }
    }
}