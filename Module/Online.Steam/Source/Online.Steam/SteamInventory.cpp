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

#include "SteamInventory.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Inventory::Inventory(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener)
        : mDispatcher { Events },
          mInventory  { SteamAPI_SteamInventory_v003() },
          mListener   { Listener }
    {
        Events.Listen<InventoryResultReady, & Inventory::OnResult>(this);
        Events.Listen<InventoryDefinitionUpdate, & Inventory::OnDefine>(this);
        Events.Listen<MicroTxnAuthorizationResponse, & Inventory::OnPurchase>(this);

        SteamAPI_LoadItemDefinitions(mInventory);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::Fetch(AnyRef<Listed> Callback)
    {
        SInt32     Handle = 0;
        const Bool Taken  = SteamAPI_GetAllItems(mInventory, AddressOf(Handle));

        Expect(Taken, Handle, Move(Callback));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::Drop(UInt32 Kind, AnyRef<Listed> Callback)
    {
        SInt32     Handle = 0;
        const Bool Taken  = SteamAPI_TriggerItemDrop(mInventory, AddressOf(Handle), Kind);

        Expect(Taken, Handle, Move(Callback));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::Consume(UInt64 Instance, UInt32 Count, AnyRef<Listed> Callback)
    {
        SInt32     Handle = 0;
        const Bool Taken  = SteamAPI_ConsumeItem(mInventory, AddressOf(Handle), Instance, Count);

        Expect(Taken, Handle, Move(Callback));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::Craft(UInt32 Kind, ConstSpan<UInt64> Spent, ConstSpan<UInt32> Counts, AnyRef<Listed> Callback)
    {
        ZY_ASSERT(Spent.GetSize() == Counts.GetSize(), "Every stack spent from takes a count");

        // The runtime makes one item of one kind at a time.
        const UInt32 Made   = 1;
        SInt32       Handle = 0;
        const Bool   Taken  = SteamAPI_ExchangeItems(
            mInventory,
            AddressOf(Handle),
            AddressOf(Kind),
            AddressOf(Made),
            1,
            Spent.GetData(),
            Counts.GetData(),
            Spent.GetSize());

        Expect(Taken, Handle, Move(Callback));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::Purchase(ConstSpan<UInt32> Kinds, ConstSpan<UInt32> Counts, AnyRef<Reply> Callback)
    {
        ZY_ASSERT(Kinds.GetSize() == Counts.GetSize(), "Every kind bought takes a count");

        const UInt64 Call = SteamAPI_StartPurchase(mInventory, Kinds.GetData(), Counts.GetData(), Kinds.GetSize());

        mDispatcher.Await<InventoryStartPurchaseResult>(
            Call, [Callback = Move(Callback)](ConstPtr<InventoryStartPurchaseResult> Answer)
        {
            Callback(Answer && Answer->Code == Result::Success);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::Quote(AnyRef<Priced> Callback)
    {
        const UInt64 Call = SteamAPI_RequestPrices(mInventory);

        mDispatcher.Await<InventoryRequestPricesResult>(
            Call, [Callback = Move(Callback)](ConstPtr<InventoryRequestPricesResult> Answer)
        {
            Callback(Answer && Answer->Code == Result::Success ? StrConvert(Answer->Currency.GetData()) : Text());
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Inventory::GetPrice(UInt32 Kind, Ref<UInt64> Current, Ref<UInt64> Base) const
    {
        return SteamAPI_GetItemPrice(mInventory, Kind, AddressOf(Current), AddressOf(Base));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstSpan<UInt32> Inventory::GetKinds()
    {
        UInt32 Count = 0;

        mKinds.Clear();

        // The runtime answers how many kinds there are when handed nowhere to write them.
        if (SteamAPI_GetItemDefinitionIDs(mInventory, nullptr, AddressOf(Count)))
        {
            mKinds.Resize(Count);
            SteamAPI_GetItemDefinitionIDs(mInventory, mKinds.GetData(), AddressOf(Count));
        }
        return mKinds;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Str Inventory::GetProperty(UInt32 Kind, Text Key) const
    {
        Array<Char, kLength> Value;
        UInt32               Size = kLength;

        const Bool Read = SteamAPI_GetItemDefinitionProperty(
            mInventory, Kind, Label(Key).GetData(), Value.GetData(), AddressOf(Size));

        if (Read)
        {
            return StrConvert(Value.GetData());
        }
        return Str();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::Expect(Bool Taken, SInt32 Handle, AnyRef<Listed> Callback)
    {
        if (Taken)
        {
            mPending.Assign(Handle, Move(Callback));
        }
        else
        {
            // A request the runtime refused is answered like a call it refused, on the next poll.
            mDispatcher.Await<InventoryResultReady>(0, [Callback = Move(Callback)](ConstPtr<InventoryResultReady>)
            {
                Callback(false, ConstSpan<Item>());
            });
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::OnResult(ConstRef<InventoryResultReady> Event)
    {
        const Bool            Done  = (Event.Code == Result::Success);
        UInt32                Count = 0;
        Sequence<ItemDetails> Details;
        Sequence<Item>        Stacks;

        // The runtime answers how many stacks a result holds when handed nowhere to write them.
        if (Done && SteamAPI_GetResultItems(mInventory, Event.Handle, nullptr, AddressOf(Count)))
        {
            Details.Resize(Count);
            SteamAPI_GetResultItems(mInventory, Event.Handle, Details.GetData(), AddressOf(Count));
        }
        SteamAPI_DestroyResult(mInventory, Event.Handle);

        for (UInt Index = 0; Index < Details.GetSize(); ++Index)
        {
            ConstRef<ItemDetails> Detail = Details[Index];

            const Bool Tradable = (Detail.Flags & kBound) == 0;
            const Bool Gone     = (Detail.Flags & kRemoved) != 0;
            Stacks.Append(Item(Detail.Instance, Detail.Definition, Detail.Quantity, Tradable, Gone));
        }

        if (Listed Callback; mPending.Extract(Event.Handle, Callback))
        {
            Callback(Done, Stacks);
        }
        else if (!Stacks.IsEmpty())
        {
            // The load of the kinds fills a result of its own, which holds no stacks and tells nothing.
            mListener->OnItems();
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::OnDefine(ConstRef<InventoryDefinitionUpdate> Event)
    {
        mListener->OnKinds();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Inventory::OnPurchase(ConstRef<MicroTxnAuthorizationResponse> Event)
    {
        mListener->OnPurchase(Event.Order, Event.Authorized != 0);
    }
}