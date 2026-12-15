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

#include "SteamProgress.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Progress::Progress(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener)
        : mDispatcher { Events },
          mStats      { SteamAPI_SteamUserStats_v013() },
          mUtils      { SteamAPI_SteamUtils_v011() },
          mListener   { Listener }
    {
        Events.Listen<UserStatsReceived, & Progress::OnReceive>(this);
        Events.Listen<UserStatsStored, & Progress::OnStore>(this);
        Events.Listen<UserAchievementIconFetched, & Progress::OnIcon>(this);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Progress::IsUnlocked(Text Name) const
    {
        Bool Unlocked = false;

        return SteamAPI_GetAchievement(mStats, Label(Name).GetData(), AddressOf(Unlocked)) && Unlocked;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::Unlock(Text Name)
    {
        if (!SteamAPI_SetAchievement(mStats, Label(Name).GetData()))
        {
            LOG_W("Steam: The achievement '{0}' is not known, or the player's progress has yet to arrive", Name);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::Lock(Text Name)
    {
        if (!SteamAPI_ClearAchievement(mStats, Label(Name).GetData()))
        {
            LOG_W("Steam: The achievement '{0}' is not known, or the player's progress has yet to arrive", Name);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::Indicate(Text Name, UInt32 Current, UInt32 Maximum)
    {
        SteamAPI_IndicateAchievementProgress(mStats, Label(Name).GetData(), Current, Maximum);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::SetInteger(Text Name, SInt32 Value)
    {
        if (!SteamAPI_SetStatInt32(mStats, Label(Name).GetData(), Value))
        {
            LOG_W("Steam: The statistic '{0}' is not a whole number, or the player's progress has yet to arrive", Name);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    SInt32 Progress::GetInteger(Text Name) const
    {
        SInt32 Value = 0;

        SteamAPI_GetStatInt32(mStats, Label(Name).GetData(), AddressOf(Value));
        return Value;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::SetReal(Text Name, Real32 Value)
    {
        if (!SteamAPI_SetStatFloat(mStats, Label(Name).GetData(), Value))
        {
            LOG_W("Steam: The statistic '{0}' is not a real, or the player's progress has yet to arrive", Name);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Progress::GetReal(Text Name) const
    {
        Real32 Value = 0.0f;

        SteamAPI_GetStatFloat(mStats, Label(Name).GetData(), AddressOf(Value));
        return Value;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::Store(AnyRef<Reply> Callback)
    {
        if (SteamAPI_StoreStats(mStats))
        {
            mReplies.Append(Move(Callback));
        }
        else
        {
            // A store the runtime refused is answered like a call it refused, on the next poll.
            mDispatcher.Await<UserStatsStored>(0, [Callback = Move(Callback)](ConstPtr<UserStatsStored>)
            {
                Callback(false);
            });
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::Reset(Bool Achievements)
    {
        SteamAPI_ResetAllStats(mStats, Achievements);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstSpan<Progress::Achievement> Progress::GetAchievements()
    {
        const UInt32 Count = SteamAPI_GetNumAchievements(mStats);

        mAchievements.Clear();

        for (UInt32 Index = 0; Index < Count; ++Index)
        {
            const ConstPtr<Char> Name = SteamAPI_GetAchievementName(mStats, Index);
            Achievement          Entry;
            UInt32               Time = 0;

            Entry.Name        = StrConvert(Name);
            Entry.Title       = StrConvert(SteamAPI_GetAchievementDisplayAttribute(mStats, Name, "name"));
            Entry.Description = StrConvert(SteamAPI_GetAchievementDisplayAttribute(mStats, Name, "desc"));
            Entry.Hidden      = StrConvert(SteamAPI_GetAchievementDisplayAttribute(mStats, Name, "hidden")) == "1";

            SteamAPI_GetAchievementAndUnlockTime(mStats, Name, AddressOf(Entry.Unlocked), AddressOf(Time));
            SteamAPI_GetAchievementAchievedPercent(mStats, Name, AddressOf(Entry.Share));

            Entry.Time = Time;
            mAchievements.Append(Move(Entry));
        }
        return mAchievements;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Progress::GetIcon(Text Name, Ref<Sequence<Byte>> Pixels) const
    {
        const SInt32 Image = SteamAPI_GetAchievementIcon(mStats, Label(Name).GetData());

        UInt32 Width  = 0;
        UInt32 Height = 0;

        // The runtime answers 0 for an icon it is still bringing down.
        if (Image <= 0 || !SteamAPI_GetImageSize(mUtils, Image, AddressOf(Width), AddressOf(Height)))
        {
            return 0;
        }

        Pixels.Resize(Width * Height * 4);

        SteamAPI_GetImageRGBA(mUtils, Image, Pixels.GetData(), static_cast<SInt32>(Pixels.GetSize()));
        return Width;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Progress::GetRange(Text Name, Ref<Real32> Minimum, Ref<Real32> Maximum) const
    {
        const Label Key(Name);
        SInt32      Low  = 0;
        SInt32      High = 0;

        // The runtime answers only through the entry of the kind the statistic behind the achievement is kept as.
        if (SteamAPI_GetAchievementProgressLimitsFloat(mStats, Key.GetData(), AddressOf(Minimum), AddressOf(Maximum)))
        {
            return true;
        }

        if (SteamAPI_GetAchievementProgressLimitsInt32(mStats, Key.GetData(), AddressOf(Low), AddressOf(High)))
        {
            Minimum = static_cast<Real32>(Low);
            Maximum = static_cast<Real32>(High);
            return true;
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::Load(Player Other, AnyRef<Reply> Callback)
    {
        const UInt64 Call = SteamAPI_RequestUserStats(mStats, Other);

        mDispatcher.Await<UserStatsReceived>(Call, [Callback = Move(Callback)](ConstPtr<UserStatsReceived> Answer)
        {
            Callback(Answer && Answer->Code == Result::Success);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Progress::IsUnlocked(Player Other, Text Name) const
    {
        Bool Unlocked = false;

        return SteamAPI_GetUserAchievement(mStats, Other, Label(Name).GetData(), AddressOf(Unlocked)) && Unlocked;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    SInt32 Progress::GetInteger(Player Other, Text Name) const
    {
        SInt32 Value = 0;

        SteamAPI_GetUserStatInt32(mStats, Other, Label(Name).GetData(), AddressOf(Value));
        return Value;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Progress::GetReal(Player Other, Text Name) const
    {
        Real32 Value = 0.0f;

        SteamAPI_GetUserStatFloat(mStats, Other, Label(Name).GetData(), AddressOf(Value));
        return Value;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::Survey(AnyRef<Reply> Callback)
    {
        using Ready = GlobalAchievementPercentagesReady;

        const UInt64 Call = SteamAPI_RequestGlobalAchievementPercentages(mStats);

        mDispatcher.Await<Ready>(Call, [Callback = Move(Callback)](ConstPtr<Ready> Answer)
        {
            Callback(Answer && Answer->Code == Result::Success);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::OnReceive(ConstRef<UserStatsReceived> Event)
    {
        // The runtime tells of every player whose progress was loaded, not only the one it was opened for.
        if (Event.Code == Result::Success && Event.Player.Value == SteamAPI_GetSteamID(SteamAPI_SteamUser_v023()))
        {
            mListener->OnProgress();
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::OnStore(ConstRef<UserStatsStored> Event)
    {
        if (!mReplies.IsEmpty())
        {
            const Reply Callback = Move(mReplies.GetFront());

            mReplies.Remove(0);
            Callback(Event.Code == Result::Success);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::OnIcon(ConstRef<UserAchievementIconFetched> Event)
    {
        mListener->OnIcon(StrConvert(Event.Name.GetData()));
    }
}