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

#include "SteamServer.hpp"
#include "SteamPassport.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::Online::Steam
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Server::Server(AnyRef<Loader> Runtime, ConstRetainer<Handler> Listener)
        : mLoader     { Move(Runtime) },
          mListener   { Listener },
          mDispatcher { SteamGameServer_GetHSteamPipe() },
          mServer     { SteamAPI_SteamGameServer_v015() },
          mRelay      { mDispatcher, true, Listener },
          mReferee    { mDispatcher }
    {
        mDispatcher.Listen<ValidateAuthTicketResponse, & Server::OnVerdict>(this);
        mDispatcher.Listen<ServerConnectFailure, & Server::OnFailure>(this);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Server::~Server()
    {
        SteamAPI_ISteamGameServer_LogOff(mServer);

        SteamGameServer_Shutdown();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Poll()
    {
        mDispatcher.Poll();
        mRelay.Poll();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Player Server::GetIdentity() const
    {
        return SteamAPI_ISteamGameServer_GetSteamID(mServer);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::IsOnline() const
    {
        return SteamAPI_ISteamGameServer_BLoggedOn(mServer);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::Admit(Player Guest, ConstSpan<Byte> Proof)
    {
        const SInt32 Size = static_cast<SInt32>(Proof.GetSize());

        return SteamAPI_ISteamGameServer_BeginAuthSession(mServer, Proof.GetData(), Size, Guest) == 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Dismiss(Player Guest)
    {
        SteamAPI_ISteamGameServer_EndAuthSession(mServer, Guest);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ref<Online::Relay> Server::GetRelay()
    {
        return mRelay;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ref<Online::Referee> Server::GetReferee()
    {
        return mReferee;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::Owns(Player Guest, UInt32 Content) const
    {
        return SteamAPI_ISteamGameServer_UserHasLicenseForApp(mServer, Guest, Content) == 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::IsSecure() const
    {
        return SteamAPI_ISteamGameServer_BSecure(mServer);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::IsOutdated()
    {
        return SteamAPI_ISteamGameServer_WasRestartRequested(mServer);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::OnVerdict(ConstRef<ValidateAuthTicketResponse> Event)
    {
        mListener->OnVerdict(Event.Guest.Value, Event.Owner.Value, Passport::Judge(Event.Response));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::OnFailure(ConstRef<ServerConnectFailure> Event)
    {
        LOG_W("Steam: The server could not reach the service, which answered {0}", static_cast<SInt32>(Event.Code));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Apply(Text Option, Ref<Setup> Output)
    {
        const Text Key   = StrBefore(Option, '=');
        const Text Value = StrAfter(Option, '=');
        UInt       Cursor = 0;

        if (Key == "port")
        {
            Output.Port = StrExtractNumber<10, UInt16>(Value, Cursor);
        }
        else if (Key == "query")
        {
            Output.Query = StrExtractNumber<10, UInt16>(Value, Cursor);
        }
        else if (Key == "secure")
        {
            Output.Secure = (Value == "on");
        }
        else if (Key == "listen")
        {
            Output.Listen = (Value == "on");
        }
        else if (Key == "version")
        {
            Output.Version = Value;
        }
        else if (Key == "token")
        {
            Output.Token = Value;
        }
        else if (!Option.IsEmpty())
        {
            LOG_E("Steam: The option '{0}' is not known, so the server is opened without it", Option);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Announce(ConstRef<Setup> Wanted, UInt32 Application)
    {
        const Ptr<ISteamGameServer> Host = SteamAPI_SteamGameServer_v015();

        // The service knows a game by its number, which also stands in for the folder and description it asks for.
        Str Product;
        Product.Format("{0}", Application);

        SteamAPI_ISteamGameServer_SetProduct(Host, Product.GetData());
        SteamAPI_ISteamGameServer_SetModDir(Host, Product.GetData());
        SteamAPI_ISteamGameServer_SetGameDescription(Host, Product.GetData());
        SteamAPI_ISteamGameServer_SetDedicatedServer(Host, !Wanted.Listen);

        if (Wanted.Token.IsEmpty())
        {
            SteamAPI_ISteamGameServer_LogOnAnonymous(Host);
        }
        else
        {
            SteamAPI_ISteamGameServer_LogOn(Host, Wanted.Token.GetData());
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Unique<Online::Server> Server::Open(Text Address, ConstRetainer<Handler> Listener)
    {
        Loader Runtime;

        if (!Runtime.Open())
        {
            return Unique<Online::Server>();
        }

        Setup Wanted;

        StrSplit(StrAfter(Address, '?'), '&', [& Wanted](Text Option)
        {
            Apply(Option, Wanted);
        });

        Array<Char, kLength> Reason;
        const SInt32         Mode = (Wanted.Secure ? kSecure : kAuthentic);
        const SInt32         Result
            = SteamInternal_GameServer_Init_V2(
                0, Wanted.Port, Wanted.Query, Mode, Wanted.Version.GetData(), kInterfaces, Reason.GetData());

        if (Result != 0)
        {
            LOG_E("Steam: {0}", StrConvert(Reason.GetData()));
            return Unique<Online::Server>();
        }
        SteamAPI_ManualDispatch_Init();

        UInt         Cursor      = 0;
        const UInt32 Application = StrExtractNumber<10, UInt32>(Address, Cursor);
        const UInt32 Running     = SteamAPI_GetAppID(SteamAPI_SteamGameServerUtils_v011());

        if (Application != 0 && Application != Running)
        {
            LOG_E("Steam: The server runs application {0}, not {1} as the address asks", Running, Application);

            SteamGameServer_Shutdown();
            return Unique<Online::Server>();
        }

        Announce(Wanted, Running);
        return Unique<Server>::Create(Move(Runtime), Listener);
    }
}