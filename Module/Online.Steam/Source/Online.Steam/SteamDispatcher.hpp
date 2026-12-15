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

#include "SteamApi.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the queue the runtime leaves its callbacks on, drained by hand so each one lands in a poll.
    class Dispatcher final
    {
    public:

        /// \brief Constructs a dispatcher over a pipe of the runtime.
        ///
        /// \param Pipe The pipe to drain, which is the player's or the game server's.
        explicit Dispatcher(SInt32 Pipe);

        /// \brief Hands every callback and answer that arrived since the last call to whoever waits for it.
        void Poll();

        /// \brief Hears a callback of the runtime for as long as the dispatcher lives.
        ///
        /// \tparam Type   The mirror of the callback's payload.
        /// \tparam Method The method handed each payload.
        /// \param Object  The object the method is called on, which must outlive the dispatcher.
        template<typename Type, auto Method, typename Class>
        ZY_INLINE void Listen(Ptr<Class> Object)
        {
            mListeners.Assign(Type::kCallback, [Object](ConstSpan<Byte> Payload)
            {
                (Object->*Method)(Read<Type>(Payload));
            });
        }

        /// \brief Waits for the answer to a call the runtime runs on its own time.
        ///
        /// \tparam Type    The mirror of the answer's payload.
        /// \param Call     The call as the runtime numbered it, or 0 when the runtime refused it outright.
        /// \param Callback The callable handed the answer on a later poll, or `nullptr` when the call failed.
        template<typename Type, typename Callable>
        ZY_INLINE void Await(UInt64 Call, AnyRef<Callable> Callback)
        {
            Expect(Call, Type::kCallback, sizeof(Type), [Callback = Move(Callback)](ConstPtr<void> Payload)
            {
                Callback(static_cast<ConstPtr<Type>>(Payload));
            });
        }

    private:

        /// \brief The function handed the bytes of a callback's payload.
        using Listener = Delegate<void(ConstSpan<Byte>)>;

        /// \brief The function handed the payload of an answer, or `nullptr` when its call failed.
        using Reply    = Delegate<void(ConstPtr<void>)>;

        /// \brief Represents an answer somebody waits for.
        struct Waiter final
        {
            /// The number the runtime knows the answer's payload by.
            SInt32 Callback = 0;

            /// The size of the answer's payload, in bytes.
            UInt32 Size     = 0;

            /// The function to hand the answer to.
            Reply  Function;
        };

        /// \brief Keeps a function until the answer to its call arrives.
        ///
        /// \param Call     The call as the runtime numbered it, or 0 when the runtime refused it outright.
        /// \param Callback The number the runtime knows the answer's payload by.
        /// \param Size     The size of the answer's payload, in bytes.
        /// \param Function The function to hand the answer to.
        void Expect(UInt64 Call, SInt32 Callback, UInt32 Size, AnyRef<Reply> Function);

        /// \brief Fetches the answer to a call and hands it to the function that waits for it.
        ///
        /// \param Event The notice that the answer is there to fetch.
        void Complete(ConstRef<CallCompleted> Event);

        /// \brief Reads the bytes of a payload as the mirror they were laid out by.
        ///
        /// \param Payload The bytes of the payload, which must be as many as the mirror takes.
        /// \return The payload, which lives as long as its bytes.
        template<typename Type>
        ZY_INLINE static ConstRef<Type> Read(ConstSpan<Byte> Payload)
        {
            ZY_ASSERT(Payload.GetSize() == sizeof(Type), "The runtime lays the callback out another way");

            return * reinterpret_cast<ConstPtr<Type>>(Payload.GetData());
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        SInt32                  mPipe;
        Table<SInt32, Listener> mListeners;
        Table<UInt64, Waiter>   mWaiters;
        Sequence<Reply>         mRefused;
        Sequence<Byte>          mScratch;
    };
}