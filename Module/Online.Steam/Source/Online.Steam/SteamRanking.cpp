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

#include "SteamRanking.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ranking::Ranking(Ref<Dispatcher> Events)
        : mDispatcher { Events },
          mStats      { SteamAPI_SteamUserStats_v013() }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ranking::Find(Text Name, AnyRef<Found> Callback)
    {
        const UInt64 Call = SteamAPI_FindLeaderboard(mStats, Label(Name).GetData());

        mDispatcher.Await<LeaderboardFindResult>(
            Call, [Callback = Move(Callback)](ConstPtr<LeaderboardFindResult> Answer)
        {
            Callback(Answer && Answer->Found ? Answer->Board : 0);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ranking::Create(Text Name, Order Sort, Format Measure, AnyRef<Found> Callback)
    {
        // The runtime counts both from 1, keeping 0 for a leaderboard that says neither.
        const UInt64 Call = SteamAPI_FindOrCreateLeaderboard(
            mStats, Label(Name).GetData(), static_cast<SInt32>(Sort) + 1, static_cast<SInt32>(Measure) + 1);

        mDispatcher.Await<LeaderboardFindResult>(
            Call, [Callback = Move(Callback)](ConstPtr<LeaderboardFindResult> Answer)
        {
            Callback(Answer && Answer->Found ? Answer->Board : 0);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ranking::Submit(
        Board             Target,
        SInt32            Score,
        ConstSpan<SInt32> Details,
        Bool              Force,
        AnyRef<Placed>    Callback)
    {
        ZY_ASSERT(Details.GetSize() <= kDetails, "A score keeps 64 numbers at most");

        const UInt64 Call = SteamAPI_UploadLeaderboardScore(
            mStats, Target, Force ? kForce : kKeep, Score, Details.GetData(), static_cast<SInt32>(Details.GetSize()));

        mDispatcher.Await<LeaderboardScoreUploaded>(
            Call, [Callback = Move(Callback)](ConstPtr<LeaderboardScoreUploaded> Answer)
        {
            Callback(Answer && Answer->Success, Answer && Answer->Changed ? static_cast<UInt32>(Answer->Rank) : 0);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ranking::Fetch(Board Target, Scope From, SInt32 First, SInt32 Last, AnyRef<Listed> Callback)
    {
        const UInt64 Call = SteamAPI_DownloadLeaderboardEntries(mStats, Target, static_cast<SInt32>(From), First, Last);

        mDispatcher.Await<LeaderboardScoresDownloaded>(
            Call, [this, Callback = Move(Callback)](ConstPtr<LeaderboardScoresDownloaded> Answer)
        {
            List(Answer, Callback);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ranking::Fetch(Board Target, ConstSpan<Player> Owners, AnyRef<Listed> Callback)
    {
        ZY_ASSERT(Owners.GetSize() <= kOwners, "The places of 100 players at most are read at once");

        const UInt64 Call = SteamAPI_DownloadLeaderboardEntriesForUsers(
            mStats, Target, Owners.GetData(), static_cast<SInt32>(Owners.GetSize()));

        mDispatcher.Await<LeaderboardScoresDownloaded>(
            Call, [this, Callback = Move(Callback)](ConstPtr<LeaderboardScoresDownloaded> Answer)
        {
            List(Answer, Callback);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Ranking::GetCount(Board Target) const
    {
        return static_cast<UInt32>(SteamAPI_GetLeaderboardEntryCount(mStats, Target));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Text Ranking::GetName(Board Target) const
    {
        return StrConvert(SteamAPI_GetLeaderboardName(mStats, Target));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ranking::Order Ranking::GetOrder(Board Target) const
    {
        const SInt32 Method = SteamAPI_GetLeaderboardSortMethod(mStats, Target);

        // The runtime counts the orders from 1 and answers 0 for a leaderboard that says none.
        return (Method > 0 ? static_cast<Order>(Method - 1) : Order::Ascending);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ranking::Format Ranking::GetFormat(Board Target) const
    {
        const SInt32 Type = SteamAPI_GetLeaderboardDisplayType(mStats, Target);

        // The runtime counts the formats from 1 and answers 0 for a leaderboard that says none.
        return (Type > 0 ? static_cast<Format>(Type - 1) : Format::Number);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ranking::List(ConstPtr<LeaderboardScoresDownloaded> Answer, ConstRef<Listed> Callback) const
    {
        Sequence<Entry> Places;

        for (SInt32 Index = 0; Answer && Index < Answer->Count; ++Index)
        {
            LeaderboardEntry        Place;
            Array<SInt32, kDetails> Details;

            const Bool Read = SteamAPI_GetDownloadedLeaderboardEntry(
                mStats, Answer->Entries, Index, AddressOf(Place), Details.GetData(), kDetails);

            if (Read)
            {
                Entry Item(Place.Player.Value, static_cast<UInt32>(Place.Rank), Place.Score);
                Item.Details.Append(ConstSpan(Details.GetData(), static_cast<UInt>(Place.Details)));

                Places.Append(Move(Item));
            }
        }
        Callback(Places);
    }
}