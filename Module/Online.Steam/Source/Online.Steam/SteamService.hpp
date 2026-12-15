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

#include "SteamCatalog.hpp"
#include "SteamCloud.hpp"
#include "SteamInventory.hpp"
#include "SteamLoader.hpp"
#include "SteamMatchmaker.hpp"
#include "SteamPassport.hpp"
#include "SteamProgress.hpp"
#include "SteamRanking.hpp"
#include "SteamRelay.hpp"
#include "SteamRoster.hpp"
#include <Online.Core/Service.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    /// \brief Represents the player's session with Steam, held through the runtime Valve ships with a game.
    class Service final : public Online::Service
    {
    public:

        /// \brief Constructs the session of the player the runtime was opened for.
        ///
        /// \param Runtime  The loader that holds the runtime, which the session keeps until it closes.
        /// \param Listener The handler told what the service says without being asked.
        Service(AnyRef<Loader> Runtime, ConstRetainer<Handler> Listener);

        /// \brief Closes the session and lets go of the runtime.
        ~Service() override;

        /// \see ZyPlugin::Online::Service::Poll()
        void Poll() override;

        /// \see ZyPlugin::Online::Service::GetPlayer()
        Player GetPlayer() const override;

        /// \see ZyPlugin::Online::Service::GetName()
        Text GetName() const override;

        /// \see ZyPlugin::Online::Service::GetApplication()
        UInt32 GetApplication() const override;

        /// \see ZyPlugin::Online::Service::GetLanguage()
        Text GetLanguage() const override;

        /// \see ZyPlugin::Online::Service::GetTime()
        SInt64 GetTime() const override;

        /// \see ZyPlugin::Online::Service::IsOnline()
        Bool IsOnline() const override;

        /// \see ZyPlugin::Online::Service::Filter(Writing, Player, Text)
        Str Filter(Writing Kind, Player Author, Text Words) const override;

        /// \see ZyPlugin::Online::Service::GetCatalog()
        Ref<Online::Catalog> GetCatalog() override;

        /// \see ZyPlugin::Online::Service::GetRoster()
        Ref<Online::Roster> GetRoster() override;

        /// \see ZyPlugin::Online::Service::GetProgress()
        Ref<Online::Progress> GetProgress() override;

        /// \see ZyPlugin::Online::Service::GetRanking()
        Ref<Online::Ranking> GetRanking() override;

        /// \see ZyPlugin::Online::Service::GetCloud()
        Ref<Online::Cloud> GetCloud() override;

        /// \see ZyPlugin::Online::Service::GetInventory()
        Ref<Online::Inventory> GetInventory() override;

        /// \see ZyPlugin::Online::Service::GetPassport()
        Ref<Online::Passport> GetPassport() override;

        /// \see ZyPlugin::Online::Service::GetMatchmaker()
        Ref<Online::Matchmaker> GetMatchmaker() override;

        /// \see ZyPlugin::Online::Service::GetRelay()
        Ref<Online::Relay> GetRelay() override;

    private:

        /// \brief Maximum number of characters the runtime explains a refusal in.
        static constexpr UInt32 kLength = 1024;

        /// \brief Tells the handler the overlay opened over the game or closed.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnOverlay(ConstRef<GameOverlayActivated> Event);

        /// \brief Tells the handler the service answers again.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnConnect(ConstRef<ServersConnected> Event);

        /// \brief Tells the handler the service stopped answering.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnDisconnect(ConstRef<ServersDisconnected> Event);

        /// \brief Tells the handler the service wants the game to end.
        ///
        /// \param Event The notice as the runtime wrote it.
        void OnQuit(ConstRef<Shutdown> Event);

    public:

        /// \brief Checks whether the game was started outside Steam, which then starts it again through its client.
        ///
        /// \param Address The application, as the service numbers it.
        /// \return `true` when Steam is starting the game again and this run must end, `false` to carry on.
        static Bool Relaunch(Text Address);

        /// \brief Opens the session of the player signed in to the Steam client.
        ///
        /// \param Address  The application the session is for, or empty for whichever the client started.
        /// \param Listener The handler told what the service says without being asked.
        /// \return The session, or nothing when the runtime is missing, Steam is closed or the application differs.
        static Unique<Online::Service> Open(Text Address, ConstRetainer<Handler> Listener);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Loader             mLoader;
        Dispatcher         mDispatcher;
        Ptr<ISteamUser>    mUser;
        Ptr<ISteamFriends> mFriends;
        Ptr<ISteamUtils>   mUtils;
        Ptr<ISteamApps>    mApps;
        Retainer<Handler>  mListener;
        Catalog            mCatalog;
        Roster             mRoster;
        Progress           mProgress;
        Ranking            mRanking;
        Cloud              mCloud;
        Inventory          mInventory;
        Passport           mPassport;
        Matchmaker         mMatchmaker;
        Relay              mRelay;
    };
}