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
#include <Online.Core/Catalog.hpp>
#include <Online.Core/Handler.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents what of the application the player owns, as Steam's apps interface tells it.
    class Catalog final : public Online::Catalog
    {
    public:

        /// \brief Constructs the catalog of the application the runtime was opened for.
        ///
        /// \param Events   The dispatcher that tells of content installed and commands handed over.
        /// \param Listener The handler told of content installed and commands handed over.
        Catalog(Ref<Dispatcher> Events, ConstRetainer<Handler> Listener);

        /// \see ZyPlugin::Online::Catalog::Owns(UInt32)
        Bool Owns(UInt32 Content) const override;

        /// \see ZyPlugin::Online::Catalog::IsInstalled(UInt32)
        Bool IsInstalled(UInt32 Content) const override;

        /// \see ZyPlugin::Online::Catalog::Install(UInt32)
        void Install(UInt32 Content) override;

        /// \see ZyPlugin::Online::Catalog::Uninstall(UInt32)
        void Uninstall(UInt32 Content) override;

        /// \see ZyPlugin::Online::Catalog::GetBuild()
        UInt32 GetBuild() const override;

        /// \see ZyPlugin::Online::Catalog::GetBranch()
        Str GetBranch() const override;

        /// \see ZyPlugin::Online::Catalog::GetCommand()
        Str GetCommand() const override;

        /// \see ZyPlugin::Online::Catalog::GetAddons()
        ConstSpan<Addon> GetAddons() override;

        /// \see ZyPlugin::Online::Catalog::GetDownload(UInt32, Ref<UInt64>, Ref<UInt64>)
        Bool GetDownload(UInt32 Content, Ref<UInt64> Done, Ref<UInt64> Total) const override;

        /// \see ZyPlugin::Online::Catalog::GetFolder(UInt32)
        Str GetFolder(UInt32 Content) const override;

        /// \see ZyPlugin::Online::Catalog::GetOwner()
        Player GetOwner() const override;

        /// \see ZyPlugin::Online::Catalog::GetParameter(Text)
        Text GetParameter(Text Key) const override;

    private:

        /// \brief Maximum number of characters a branch, a command line, a name or a folder is read in.
        static constexpr SInt32 kLength = 1024;

        /// \brief Tells the handler of content the runtime finished installing.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnInstall(ConstRef<DlcInstalled> Event);

        /// \brief Tells the handler the runtime handed the running game a new command.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnLaunch(ConstRef<LaunchParameters> Event);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<ISteamApps>   mApps;
        Retainer<Handler> mListener;
        Sequence<Addon>   mAddons;
    };
}