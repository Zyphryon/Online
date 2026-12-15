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

#include "Common.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online
{
    /// \brief Represents the items the service keeps for the player, of the kinds the application set up on it.
    class Inventory
    {
    public:

        /// \brief Represents one stack of items the player holds.
        struct Item final
        {
            /// The stack, as the service numbers it.
            UInt64 Instance = 0;

            /// The kind of item the stack holds, as the application numbers it on the service.
            UInt32 Kind     = 0;

            /// The number of items left in the stack.
            UInt32 Count    = 0;

            /// `true` when the player may trade the stack away, `false` when it stays with them.
            Bool   Tradable = false;

            /// `true` when the stack left the player's items, `false` while they hold it.
            Bool   Gone     = false;
        };

        /// \brief The function told whether the service did as asked, and handed the stacks it read or changed.
        using Listed = Delegate<void(Bool, ConstSpan<Item>)>;

        /// \brief The function told whether the service opened its checkout.
        using Reply  = Delegate<void(Bool)>;

        /// \brief The function handed the currency prices are in, such as `USD`, or empty when the service refused.
        using Priced = Delegate<void(Text)>;

    public:

        /// \brief Destroys the inventory.
        virtual ~Inventory() = default;

        /// \brief Reads every stack the player holds.
        ///
        /// \param Callback The function handed the stacks on a later poll.
        virtual void Fetch(AnyRef<Listed> Callback) = 0;

        /// \brief Asks for the items the player earned by playing, which the service grants as often as it was set to.
        ///
        /// \param Kind     The kind that lists what may be granted, as the application numbers it on the service.
        /// \param Callback The function handed the stacks granted on a later poll, which are none when it is too soon.
        virtual void Drop(UInt32 Kind, AnyRef<Listed> Callback) = 0;

        /// \brief Uses up items of a stack for good.
        ///
        /// \param Instance The stack to take from.
        /// \param Count    The number of items to use up.
        /// \param Callback The function handed the stack as it is left on a later poll.
        virtual void Consume(UInt64 Instance, UInt32 Count, AnyRef<Listed> Callback) = 0;

        /// \brief Trades items of the player for one a recipe of the application makes of them.
        ///
        /// \param Kind     The kind of item to make, one of whose recipes must take exactly what is spent.
        /// \param Spent    The stacks to spend from.
        /// \param Counts   The number of items to spend from each stack, one for every stack.
        /// \param Callback The function handed the stacks spent from and the one made on a later poll.
        virtual void Craft(UInt32 Kind, ConstSpan<UInt64> Spent, ConstSpan<UInt32> Counts, AnyRef<Listed> Callback) = 0;

        /// \brief Opens the service's checkout for items, which \ref Handler::OnItems tells of once the player paid.
        ///
        /// \param Kinds    The kinds of item to buy.
        /// \param Counts   The number of items to buy of each kind, one for every kind.
        /// \param Callback The function told the outcome on a later poll.
        virtual void Purchase(ConstSpan<UInt32> Kinds, ConstSpan<UInt32> Counts, AnyRef<Reply> Callback) = 0;

        /// \brief Asks what the items the service sells cost the player, which \ref GetPrice then reads.
        ///
        /// \param Callback The function handed the currency on a later poll.
        virtual void Quote(AnyRef<Priced> Callback) = 0;

        /// \brief Gets what one item of a kind costs the player.
        ///
        /// \param Kind    The kind of item, as the application numbers it on the service.
        /// \param Current Receives the price asked now, in hundredths of the currency.
        /// \param Base    Receives the price before any discount, in hundredths of the currency.
        /// \return `true` when the service sells the kind, `false` when it does not or no prices were asked for.
        virtual Bool GetPrice(UInt32 Kind, Ref<UInt64> Current, Ref<UInt64> Base) const = 0;

        /// \brief Gets every kind of item the application has.
        ///
        /// \return The kinds, which live until the next call, or none while the service has yet to bring them.
        virtual ConstSpan<UInt32> GetKinds() = 0;

        /// \brief Gets one property of a kind of item.
        ///
        /// \param Kind The kind of item, as the application numbers it on the service.
        /// \param Key  The key of the property, such as `name`, `description` or `icon_url`.
        /// \return The value, or empty when the kind holds none by the key.
        virtual Str GetProperty(UInt32 Kind, Text Key) const = 0;
    };
}