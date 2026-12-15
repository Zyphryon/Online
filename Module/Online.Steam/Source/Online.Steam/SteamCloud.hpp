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
#include <Online.Core/Cloud.hpp>
#include <Online.Core/Handler.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the files Steam keeps for the player, as its remote storage interface holds them.
    class Cloud final : public Online::Cloud
    {
    public:

        /// \brief Constructs the cloud of the player the runtime was opened for.
        ///
        /// \param Events   The dispatcher that brings the answers of the service.
        /// \param Listener The handler told of files the service changed.
        Cloud(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener);

        /// \see ZyPlugin::Online::Cloud::IsEnabled()
        Bool IsEnabled() const override;

        /// \see ZyPlugin::Online::Cloud::Write(Text, ConstSpan<Byte>, AnyRef<Reply>)
        void Write(Text Name, ConstSpan<Byte> Content, AnyRef<Reply> Callback) override;

        /// \see ZyPlugin::Online::Cloud::Read(Text, AnyRef<Loaded>)
        void Read(Text Name, AnyRef<Loaded> Callback) override;

        /// \see ZyPlugin::Online::Cloud::Delete(Text)
        Bool Delete(Text Name) override;

        /// \see ZyPlugin::Online::Cloud::Exists(Text)
        Bool Exists(Text Name) const override;

        /// \see ZyPlugin::Online::Cloud::GetFiles()
        ConstSpan<File> GetFiles() override;

        /// \see ZyPlugin::Online::Cloud::GetSpace()
        UInt64 GetSpace() const override;

        /// \see ZyPlugin::Online::Cloud::SetEnabled(Bool)
        void SetEnabled(Bool Enabled) override;

        /// \see ZyPlugin::Online::Cloud::Begin()
        void Begin() override;

        /// \see ZyPlugin::Online::Cloud::End()
        void End() override;

        /// \see ZyPlugin::Online::Cloud::GetChanges()
        ConstSpan<Change> GetChanges() override;

    private:

        /// \brief Kind of change that says the service deleted a file.
        static constexpr SInt32 kDeleted = 2;

        /// \brief Tells the handler the service changed files on this machine.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnChange(ConstRef<RemoteStorageLocalFileChange> Event);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Dispatcher>          mDispatcher;
        Ptr<ISteamRemoteStorage> mStorage;
        Retainer<Handler>        mListener;
        Sequence<File>           mFiles;
        Sequence<Change>         mChanges;
        UInt32                   mWrites;
        Bool                     mEnding;
    };
}