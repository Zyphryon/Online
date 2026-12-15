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

#include <Online.Core/Handler.hpp>
#include <Online.Core/Server.hpp>
#include <Online.Core/Service.hpp>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online
{
    /// \brief Opens sessions with the online services the library was built with.
    class Online final
    {
    public:

        /// \brief Checks whether the game was started outside its service, which then starts it again by itself.
        ///
        /// \param Address The service and the application, such as `steam://480`.
        /// \return `true` when the service is starting the game again and this run must end, `false` to carry on.
        static Bool Relaunch(Text Address);

        /// \brief Opens the player's session with the service an address names.
        ///
        /// \param Address  The service and the application, such as `steam://480`.
        /// \param Listener The handler told what the service says without being asked, which must not be null.
        /// \return The session, or nothing when no service answers the address or the service is not there.
        static Unique<Service> Open(Text Address, ConstRetainer<Handler> Listener);

        /// \brief Opens this program as a game server of the service an address names.
        ///
        /// \param Address  The service, the application and the server's options, such as `steam://480?port=27015`.
        /// \param Listener The handler told of guests decided on and of peers, which must not be null.
        /// \return The server, or nothing when no service answers the address or the service refuses to start.
        static Unique<Server> Host(Text Address, ConstRetainer<Handler> Listener);

    private:

        /// \brief Scheme of the addresses Steam answers.
        static constexpr Text kSteam = "steam://";
    };
}