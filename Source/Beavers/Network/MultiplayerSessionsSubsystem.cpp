#include "Network/MultiplayerSessionsSubsystem.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Online/OnlineSessionNames.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

static const FName KEY_SERVER_NAME(TEXT("SERVER_NAME"));
static const FName KEY_SERVER_PASSWORD(TEXT("SERVER_PASSWORD"));

static bool IsLanSubsystem(UWorld* World)
{
	const IOnlineSubsystem* Subsystem = Online::GetSubsystem(World);
	return Subsystem && Subsystem->GetSubsystemName() == FName(TEXT("NULL"));
}

void UMultiplayerSessionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		SessionInterface = Subsystem->GetSessionInterface();
		UE_LOG(LogTemp, Log, TEXT("OnlineSubsystem initialized: %s"), *Subsystem->GetSubsystemName().ToString());
	}
}

void UMultiplayerSessionsSubsystem::Deinitialize()
{
	if (IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		if (IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface())
		{
			Identity->ClearOnLoginCompleteDelegate_Handle(0, LoginCompleteDelegateHandle);
		}
	}

	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);
	}

	Super::Deinitialize();
}

void UMultiplayerSessionsSubsystem::Login()
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		OnLoginComplete.Broadcast(false);
		return;
	}

	if (IsLanSubsystem(GetWorld()))
	{
		UE_LOG(LogTemp, Log, TEXT("OnlineSubsystemNull (LAN) active - skipping EOS login."));
		OnLoginComplete.Broadcast(true);
		return;
	}

	IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface();
	if (!Identity.IsValid())
	{
		OnLoginComplete.Broadcast(false);
		return;
	}

	LoginCompleteDelegateHandle = Identity->AddOnLoginCompleteDelegate_Handle(
		0,
		FOnLoginCompleteDelegate::CreateUObject(this, &ThisClass::HandleLoginComplete)
	);

	FOnlineAccountCredentials Credentials;
	Credentials.Type = TEXT("accountportal");
	Credentials.Id = TEXT("");
	Credentials.Token = TEXT("");

	if (!Identity->Login(0, Credentials))
	{
		Identity->ClearOnLoginCompleteDelegate_Handle(0, LoginCompleteDelegateHandle);
		UE_LOG(LogTemp, Warning, TEXT("Failed to start EOS login."));
		OnLoginComplete.Broadcast(false);
	}
}

void UMultiplayerSessionsSubsystem::CreateSession(int32 MaxPlayers, FString ServerName, FString Password, FString LobbyMapPath)
{
	if (!SessionInterface.IsValid())
	{
		OnCreateSessionComplete.Broadcast(false);
		return;
	}

	if (SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		SessionInterface->DestroySession(NAME_GameSession);
	}

	PendingLobbyMapPath = LobbyMapPath;

	CreateSessionCompleteDelegateHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleCreateSessionComplete)
	);

	const bool bIsLan = IsLanSubsystem(GetWorld());

	TSharedPtr<FOnlineSessionSettings> SessionSettings = MakeShareable(new FOnlineSessionSettings());
	SessionSettings->bIsLANMatch = bIsLan;
	SessionSettings->NumPublicConnections = MaxPlayers;
	SessionSettings->bAllowJoinInProgress = true;
	SessionSettings->bAllowJoinViaPresence = !bIsLan;
	SessionSettings->bShouldAdvertise = true;
	SessionSettings->bUsesPresence = !bIsLan;
	SessionSettings->bUseLobbiesIfAvailable = !bIsLan;
	SessionSettings->Set(KEY_SERVER_NAME, ServerName, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	SessionSettings->Set(KEY_SERVER_PASSWORD, Password, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	SessionSettings->Set(SEARCH_KEYWORDS, FString(TEXT("BeaversMatch")), EOnlineDataAdvertisementType::ViaOnlineService);

	UE_LOG(LogTemp, Log, TEXT("Creating session '%s' | LAN: %s | Password protected: %s"),
		*ServerName,
		bIsLan ? TEXT("Yes") : TEXT("No"),
		Password.IsEmpty() ? TEXT("No") : TEXT("Yes"));

	const ULocalPlayer* LocalPlayer = GetGameInstance()->GetFirstGamePlayer();
	if (!LocalPlayer)
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);
		OnCreateSessionComplete.Broadcast(false);
		return;
	}

	if (!SessionInterface->CreateSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, *SessionSettings))
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);
		UE_LOG(LogTemp, Warning, TEXT("Failed to create session."));
		OnCreateSessionComplete.Broadcast(false);
	}
}

void UMultiplayerSessionsSubsystem::FindSessions(int32 MaxSearchResults)
{
	if (!SessionInterface.IsValid())
	{
		OnFindSessionsComplete.Broadcast(false, {});
		return;
	}

	FindSessionsCompleteDelegateHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &ThisClass::HandleFindSessionsComplete)
	);

	const bool bIsLan = IsLanSubsystem(GetWorld());

	LastSessionSearch = MakeShareable(new FOnlineSessionSearch());
	LastSessionSearch->MaxSearchResults = MaxSearchResults;
	LastSessionSearch->bIsLanQuery = bIsLan;

	if (!bIsLan)
	{
		LastSessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
		LastSessionSearch->QuerySettings.Set(SEARCH_KEYWORDS, FString(TEXT("BeaversMatch")), EOnlineComparisonOp::Equals);
	}

	const ULocalPlayer* LocalPlayer = GetGameInstance()->GetFirstGamePlayer();
	if (!LocalPlayer)
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
		OnFindSessionsComplete.Broadcast(false, {});
		return;
	}

	if (!SessionInterface->FindSessions(*LocalPlayer->GetPreferredUniqueNetId(), LastSessionSearch.ToSharedRef()))
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
		UE_LOG(LogTemp, Warning, TEXT("Failed to start session search."));
		OnFindSessionsComplete.Broadcast(false, {});
	}
}

void UMultiplayerSessionsSubsystem::JoinSessionByIndex(int32 SessionIndex)
{
	if (!SessionInterface.IsValid() || !LastSessionSearch.IsValid() || !LastSessionSearch->SearchResults.IsValidIndex(SessionIndex))
	{
		OnJoinSessionComplete.Broadcast(false);
		return;
	}

	JoinSessionCompleteDelegateHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &ThisClass::HandleJoinSessionComplete)
	);

	const ULocalPlayer* LocalPlayer = GetGameInstance()->GetFirstGamePlayer();
	if (!LocalPlayer)
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);
		OnJoinSessionComplete.Broadcast(false);
		return;
	}

	if (!SessionInterface->JoinSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, LastSessionSearch->SearchResults[SessionIndex]))
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);
		UE_LOG(LogTemp, Warning, TEXT("Failed to join session."));
		OnJoinSessionComplete.Broadcast(false);
	}
}

void UMultiplayerSessionsSubsystem::DestroySession()
{
	if (SessionInterface.IsValid() && SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		SessionInterface->DestroySession(NAME_GameSession);
	}
}

void UMultiplayerSessionsSubsystem::SetJoinInProgressAllowed(bool bAllow)
{
	if (!SessionInterface.IsValid())
	{
		return;
	}

	if (FNamedOnlineSession* NamedSession = SessionInterface->GetNamedSession(NAME_GameSession))
	{
		NamedSession->SessionSettings.bAllowJoinInProgress = bAllow;
		NamedSession->SessionSettings.bShouldAdvertise = bAllow;
		SessionInterface->UpdateSession(NAME_GameSession, NamedSession->SessionSettings, true);
	}
}

void UMultiplayerSessionsSubsystem::HandleLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error)
{
	if (IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		if (IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface())
		{
			Identity->ClearOnLoginCompleteDelegate_Handle(LocalUserNum, LoginCompleteDelegateHandle);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("EOS Login: %s | Error: %s"), bWasSuccessful ? TEXT("Success") : TEXT("Failed"), *Error);
	OnLoginComplete.Broadcast(bWasSuccessful);
}

void UMultiplayerSessionsSubsystem::HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);
	}

	OnCreateSessionComplete.Broadcast(bWasSuccessful);

	if (!bWasSuccessful)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::OpenLevel(World, FName(*PendingLobbyMapPath), true, TEXT("listen"));
	}
}

void UMultiplayerSessionsSubsystem::HandleFindSessionsComplete(bool bWasSuccessful)
{
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
	}

	TArray<FServerInfo> Results;

	if (bWasSuccessful && LastSessionSearch.IsValid())
	{
		for (int32 i = 0; i < LastSessionSearch->SearchResults.Num(); ++i)
		{
			const FOnlineSessionSearchResult& SearchResult = LastSessionSearch->SearchResults[i];
			if (!SearchResult.IsValid())
			{
				continue;
			}

			FServerInfo Info;
			Info.SessionIndex = i;
			Info.MaxPlayers = SearchResult.Session.SessionSettings.NumPublicConnections;
			Info.CurrentPlayers = Info.MaxPlayers - SearchResult.Session.NumOpenPublicConnections;
			Info.Ping = SearchResult.PingInMs;

			if (!SearchResult.Session.SessionSettings.Get(KEY_SERVER_NAME, Info.ServerName))
			{
				Info.ServerName = SearchResult.Session.OwningUserName;
			}

			FString FoundPassword;
			if (SearchResult.Session.SessionSettings.Get(KEY_SERVER_PASSWORD, FoundPassword) && !FoundPassword.IsEmpty())
			{
				Info.bIsPasswordProtected = true;
				Info.ServerPassword = FoundPassword;
			}

			UE_LOG(LogTemp, Log, TEXT("Found server '%s' | Players: %d/%d | Private: %s"),
				*Info.ServerName,
				Info.CurrentPlayers,
				Info.MaxPlayers,
				Info.bIsPasswordProtected ? TEXT("Yes") : TEXT("No"));

			Results.Add(Info);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("FindSessions complete: %s | Found: %d"), bWasSuccessful ? TEXT("Success") : TEXT("Failed"), Results.Num());
	OnFindSessionsComplete.Broadcast(bWasSuccessful, Results);
}

void UMultiplayerSessionsSubsystem::HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);
	}

	const bool bSuccess = (Result == EOnJoinSessionCompleteResult::Success);
	if (!bSuccess)
	{
		UE_LOG(LogTemp, Warning, TEXT("HandleJoinSessionComplete failed: %s"), LexToString(Result));
	}

	OnJoinSessionComplete.Broadcast(bSuccess);

	if (!bSuccess)
	{
		return;
	}

	FString ConnectAddress;
	if (!SessionInterface->GetResolvedConnectString(NAME_GameSession, ConnectAddress))
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to resolve connect string for session."));
		return;
	}

	if (APlayerController* PC = GetGameInstance()->GetFirstLocalPlayerController())
	{
		PC->ClientTravel(ConnectAddress, ETravelType::TRAVEL_Absolute);
	}
}