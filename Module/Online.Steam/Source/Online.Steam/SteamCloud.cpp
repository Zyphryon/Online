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

#include "SteamCloud.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Cloud::Cloud(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener)
        : mDispatcher { Events },
          mStorage    { SteamAPI_SteamRemoteStorage_v016() },
          mListener   { Listener },
          mWrites     { 0 },
          mEnding     { false }
    {
        Events.Listen<RemoteStorageLocalFileChange, & Cloud::OnChange>(this);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Cloud::IsEnabled() const
    {
        return SteamAPI_IsCloudEnabledForAccount(mStorage)
            && SteamAPI_IsCloudEnabledForApp(mStorage);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cloud::Write(Text Name, ConstSpan<Byte> Content, AnyRef<Reply> Callback)
    {
        using Complete = RemoteStorageFileWriteAsyncComplete;

        const UInt32 Size = static_cast<UInt32>(Content.GetSize());
        const UInt64 Call = SteamAPI_FileWriteAsync(mStorage, Label(Name).GetData(), Content.GetData(), Size);

        ++mWrites;

        mDispatcher.Await<Complete>(Call, [this, Callback = Move(Callback)](ConstPtr<Complete> Answer)
        {
            // A group that ended while its writes were on their way closes once the last of them lands.
            if (--mWrites == 0 && mEnding)
            {
                mEnding = false;

                SteamAPI_EndFileWriteBatch(mStorage);
            }
            Callback(Answer && Answer->Code == Result::Success);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cloud::Read(Text Name, AnyRef<Loaded> Callback)
    {
        using Complete = RemoteStorageFileReadAsyncComplete;

        const Label  File(Name);
        const UInt32 Size = static_cast<UInt32>(SteamAPI_GetFileSize(mStorage, File.GetData()));
        const UInt64 Call = (Size != 0 ? SteamAPI_FileReadAsync(mStorage, File.GetData(), 0, Size) : 0);

        mDispatcher.Await<Complete>(Call, [this, Callback = Move(Callback)](ConstPtr<Complete> Answer)
        {
            Sequence<Byte> Content;

            // The runtime keeps the bytes it read until they are fetched, which it allows only while it answers.
            if (Answer && Answer->Code == Result::Success)
            {
                Content.Resize(Answer->Read);

                if (!SteamAPI_FileReadAsyncComplete(mStorage, Answer->Call, Content.GetData(), Answer->Read))
                {
                    Content.Clear();
                }
            }
            Callback(Content);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Cloud::Delete(Text Name)
    {
        return SteamAPI_FileDelete(mStorage, Label(Name).GetData());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Cloud::Exists(Text Name) const
    {
        return SteamAPI_FileExists(mStorage, Label(Name).GetData());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstSpan<Cloud::File> Cloud::GetFiles()
    {
        const SInt32 Count = SteamAPI_GetFileCount(mStorage);

        mFiles.Clear();

        for (SInt32 Index = 0; Index < Count; ++Index)
        {
            SInt32               Size = 0;
            const ConstPtr<Char> Name = SteamAPI_GetFileNameAndSize(mStorage, Index, AddressOf(Size));
            const SInt64         Time = SteamAPI_GetFileTimestamp(mStorage, Name);

            mFiles.Append(StrConvert(Name), static_cast<UInt32>(Size), Time);
        }
        return mFiles;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt64 Cloud::GetSpace() const
    {
        UInt64 Total     = 0;
        UInt64 Available = 0;

        SteamAPI_GetQuota(mStorage, AddressOf(Total), AddressOf(Available));
        return Available;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cloud::SetEnabled(Bool Enabled)
    {
        SteamAPI_SetCloudEnabledForApp(mStorage, Enabled);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cloud::Begin()
    {
        SteamAPI_BeginFileWriteBatch(mStorage);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cloud::End()
    {
        // The runtime closes a group at once, so one whose writes are still on their way waits for them.
        if (mWrites == 0)
        {
            SteamAPI_EndFileWriteBatch(mStorage);
        }
        else
        {
            mEnding = true;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstSpan<Cloud::Change> Cloud::GetChanges()
    {
        const SInt32 Count = SteamAPI_GetLocalFileChangeCount(mStorage);

        mChanges.Clear();

        for (SInt32 Index = 0; Index < Count; ++Index)
        {
            SInt32 Kind = 0;
            SInt32 Path = 0;

            const ConstPtr<Char> Name = SteamAPI_GetLocalFileChange(mStorage, Index, AddressOf(Kind), AddressOf(Path));

            mChanges.Append(StrConvert(Name), Kind == kDeleted);
        }
        return mChanges;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cloud::OnChange(ConstRef<RemoteStorageLocalFileChange> Event)
    {
        mListener->OnCloud();
    }
}