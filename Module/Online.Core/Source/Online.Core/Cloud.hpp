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
    /// \brief Represents the files the service keeps for the player and brings to every machine they play on.
    class Cloud
    {
    public:

        /// \brief Represents one file the service keeps.
        struct File final
        {
            /// The name of the file, with the folders it was written under.
            Str    Name;

            /// The size of the file, in bytes.
            UInt32 Size = 0;

            /// The time the file was last written, in seconds since 1970.
            SInt64 Time = 0;
        };

        /// \brief Represents one file the service changed on this machine while the game runs.
        struct Change final
        {
            /// The name of the file, with the folders it was written under.
            Str  Name;

            /// `true` when the file was deleted, `false` when it was written anew.
            Bool Removed = false;
        };

    public:

        /// \brief Destroys the cloud.
        virtual ~Cloud() = default;

        /// \brief Checks whether the service carries files between machines.
        ///
        /// \return `true` when files are carried, `false` when the player or the application turned that off.
        virtual Bool IsEnabled() const = 0;

        /// \brief Writes a file whole, replacing what it held.
        ///
        /// \param Name    The name of the file, which may hold folders parted by `/`.
        /// \param Content The bytes the file holds afterwards.
        /// \return `true` when the file was written, `false` when it would not fit or the name is refused.
        virtual Bool Write(Text Name, ConstSpan<Byte> Content) = 0;

        /// \brief Reads a file whole.
        ///
        /// \param Name    The name of the file.
        /// \param Content Receives the bytes of the file, replacing what it held.
        /// \return `true` when the file was read, `false` when the service keeps none by the name.
        virtual Bool Read(Text Name, Ref<Sequence<Byte>> Content) const = 0;

        /// \brief Deletes a file from this machine and every other.
        ///
        /// \param Name The name of the file.
        /// \return `true` when the file was deleted, `false` when the service keeps none by the name.
        virtual Bool Delete(Text Name) = 0;

        /// \brief Checks whether the service keeps a file.
        ///
        /// \param Name The name of the file.
        /// \return `true` when the file is kept, `false` otherwise.
        virtual Bool Exists(Text Name) const = 0;

        /// \brief Gets every file the service keeps for the player.
        ///
        /// \return The files, which live until the next call.
        virtual ConstSpan<File> GetFiles() = 0;

        /// \brief Gets how much room the player has left.
        ///
        /// \return The number of bytes the service will still take.
        virtual UInt64 GetSpace() const = 0;

        /// \brief Sets whether the service carries the application's files between machines.
        ///
        /// \param Enabled `true` to carry files, `false` to keep them on this machine, as a player's own setting asks.
        virtual void SetEnabled(Bool Enabled) = 0;

        /// \brief Begins a group of writes and deletes the service carries whole or not at all.
        virtual void Begin() = 0;

        /// \brief Ends the group of writes and deletes begun last.
        virtual void End() = 0;

        /// \brief Gets the files the service changed on this machine since the last call.
        ///
        /// \return The changes, which live until the next call.
        virtual ConstSpan<Change> GetChanges() = 0;
    };
}