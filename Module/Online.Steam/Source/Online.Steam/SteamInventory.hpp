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
#include <Online.Core/Inventory.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the items Steam keeps for the player, as its inventory interface tells of them.
    class Inventory final : public Online::Inventory
    {
    public:

        /// \brief Constructs the inventory of the player the runtime was opened for, and asks for the kinds of item.
        ///
        /// \param Events   The dispatcher that brings the answers of the service.
        /// \param Listener The handler told of items changing, kinds arriving and purchases decided on.
        Inventory(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener);

        /// \see ZyPlugin::Online::Inventory::Fetch(AnyRef<Listed>)
        void Fetch(AnyRef<Listed> Callback) override;

        /// \see ZyPlugin::Online::Inventory::Drop(UInt32, AnyRef<Listed>)
        void Drop(UInt32 Kind, AnyRef<Listed> Callback) override;

        /// \see ZyPlugin::Online::Inventory::Consume(UInt64, UInt32, AnyRef<Listed>)
        void Consume(UInt64 Instance, UInt32 Count, AnyRef<Listed> Callback) override;

        /// \see ZyPlugin::Online::Inventory::Craft(UInt32, ConstSpan<UInt64>, ConstSpan<UInt32>, AnyRef<Listed>)
        void Craft(UInt32 Kind, ConstSpan<UInt64> Spent, ConstSpan<UInt32> Counts, AnyRef<Listed> Callback) override;

        /// \see ZyPlugin::Online::Inventory::Purchase(ConstSpan<UInt32>, ConstSpan<UInt32>, AnyRef<Reply>)
        void Purchase(ConstSpan<UInt32> Kinds, ConstSpan<UInt32> Counts, AnyRef<Reply> Callback) override;

        /// \see ZyPlugin::Online::Inventory::Quote(AnyRef<Priced>)
        void Quote(AnyRef<Priced> Callback) override;

        /// \see ZyPlugin::Online::Inventory::GetPrice(UInt32, Ref<UInt64>, Ref<UInt64>)
        Bool GetPrice(UInt32 Kind, Ref<UInt64> Current, Ref<UInt64> Base) const override;

        /// \see ZyPlugin::Online::Inventory::GetKinds()
        ConstSpan<UInt32> GetKinds() override;

        /// \see ZyPlugin::Online::Inventory::GetProperty(UInt32, Text)
        Str GetProperty(UInt32 Kind, Text Key) const override;

    private:

        /// \brief Flag of a stack the player may not trade away.
        static constexpr UInt16 kBound   = 1 << 0;

        /// \brief Flag of a stack that left the player's items.
        static constexpr UInt16 kRemoved = 1 << 8;

        /// \brief Maximum number of characters a property of a kind is read in.
        static constexpr UInt32 kLength  = 1024;

        /// \brief Keeps a function until the service fills the result it waits for.
        ///
        /// \param Taken    `true` when the runtime took the request, `false` to answer it as refused on the next poll.
        /// \param Handle   The result the runtime fills.
        /// \param Callback The function to hand the stacks of the result to.
        void Expect(Bool Taken, SInt32 Handle, AnyRef<Listed> Callback);

        /// \brief Hands the stacks of a result to the function that waits for it, or tells the handler when none does.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnResult(ConstRef<InventoryResultReady> Event);

        /// \brief Tells the handler the kinds of item arrived.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnDefine(ConstRef<InventoryDefinitionUpdate> Event);

        /// \brief Tells the handler the player decided on a purchase.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnPurchase(ConstRef<MicroTxnAuthorizationResponse> Event);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Dispatcher>       mDispatcher;
        Ptr<ISteamInventory>  mInventory;
        Retainer<Handler>     mListener;
        Table<SInt32, Listed> mPending;
        Sequence<UInt32>      mKinds;
    };
}