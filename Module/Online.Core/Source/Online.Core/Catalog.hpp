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
    /// \brief Represents what of the application the player owns and has on the machine.
    class Catalog
    {
    public:

        /// \brief Represents one downloadable content of the application.
        struct Addon final
        {
            /// The content, as the service numbers it.
            UInt32 Content   = 0;

            /// The name the store sells the content under.
            Str    Name;

            /// `true` when the store still sells the content, `false` when it was withdrawn.
            Bool   Available = false;
        };

    public:

        /// \brief Destroys the catalog.
        virtual ~Catalog() = default;

        /// \brief Checks whether the player owns content.
        ///
        /// \param Content The application or one of its downloadable contents, as the service numbers it.
        /// \return `true` when the player owns the content, `false` otherwise.
        virtual Bool Owns(UInt32 Content) const = 0;

        /// \brief Checks whether content the player owns is on the machine.
        ///
        /// \param Content The downloadable content, as the service numbers it.
        /// \return `true` when the content is installed, `false` when it is not owned or not yet brought down.
        virtual Bool IsInstalled(UInt32 Content) const = 0;

        /// \brief Asks the service to bring content down, which \ref Handler::OnInstall tells of once it is there.
        ///
        /// \param Content The downloadable content to install, which the player must own.
        virtual void Install(UInt32 Content) = 0;

        /// \brief Asks the service to take content off the machine.
        ///
        /// \param Content The downloadable content to remove.
        virtual void Uninstall(UInt32 Content) = 0;

        /// \brief Gets the build of the application on the machine.
        ///
        /// \return The number the service gave the build, which grows with each one published.
        virtual UInt32 GetBuild() const = 0;

        /// \brief Gets the branch the build on the machine was published on.
        ///
        /// \return The name of the branch, `public` for the one every player gets.
        virtual Str GetBranch() const = 0;

        /// \brief Gets the command line the service started the game with.
        ///
        /// \return The command line, or empty when the service passed none.
        virtual Str GetCommand() const = 0;

        /// \brief Gets every downloadable content of the application, owned or not.
        ///
        /// \return The contents, which live until the next call.
        virtual ConstSpan<Addon> GetAddons() = 0;

        /// \brief Gets how far along content is in being brought down.
        ///
        /// \param Content The downloadable content, as the service numbers it.
        /// \param Done    Receives the number of bytes brought down.
        /// \param Total   Receives the number of bytes the content takes.
        /// \return `true` while the content is being brought down, `false` when it is not.
        virtual Bool GetDownload(UInt32 Content, Ref<UInt64> Done, Ref<UInt64> Total) const = 0;

        /// \brief Gets the folder content is installed in.
        ///
        /// \param Content The application or downloadable content, as the service numbers it.
        /// \return The folder, or empty when the content is not on the machine.
        virtual Str GetFolder(UInt32 Content) const = 0;

        /// \brief Gets the player that owns the application, which differs from the player when it is borrowed.
        ///
        /// \return The owner of the license the player plays under.
        virtual Player GetOwner() const = 0;

        /// \brief Gets one parameter of the link the service started the game from.
        ///
        /// \param Key The key of the parameter.
        /// \return The value, which lives until the next call, or empty when the link holds none.
        virtual Text GetParameter(Text Key) const = 0;
    };
}