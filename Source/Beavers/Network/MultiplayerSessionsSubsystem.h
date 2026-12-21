#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "MultiplayerSessionsSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FServerInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Network|Sessions")
	int32 SessionIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Network|Sessions")
	FString ServerName;

	UPROPERTY(BlueprintReadOnly, Category = "Network|Sessions")
	int32 CurrentPlayers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Network|Sessions")
	int32 MaxPlayers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Network|Sessions")
	int32 Ping = 0;
	
	UPROPERTY(BlueprintReadOnly, Category = "Network|Sessions")
	bool bIsPasswordProtected = false;

	UPROPERTY(BlueprintReadOnly, Category = "Network|Sessions")
	FString ServerPassword;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBeaversLoginComplete, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBeaversCreateSessionComplete, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBeaversFindSessionsComplete, bool, bWasSuccessful, const TArray<FServerInfo>&, FoundSessions);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBeaversJoinSessionComplete, bool, bWasSuccessful);

UCLASS()
class BEAVERS_API UMultiplayerSessionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Network|Sessions")
	void Login();

	UFUNCTION(BlueprintCallable, Category = "Network|Sessions")
	void CreateSession(int32 MaxPlayers = 4, FString ServerName = TEXT("Beavers Room"), FString Password = TEXT(""), FString LobbyMapPath = TEXT("/Game/Maps/M_Lobby"));

	UFUNCTION(BlueprintCallable, Category = "Network|Sessions")
	void FindSessions(int32 MaxSearchResults = 20);

	UFUNCTION(BlueprintCallable, Category = "Network|Sessions")
	void JoinSessionByIndex(int32 SessionIndex);

	UFUNCTION(BlueprintCallable, Category = "Network|Sessions")
	void DestroySession();

	/** Locks or unlocks join-in-progress on the active EOS/LAN session (lock during active match, unlock in Lobby). */
	UFUNCTION(BlueprintCallable, Category = "Network|Sessions")
	void SetJoinInProgressAllowed(bool bAllow);

	UPROPERTY(BlueprintAssignable, Category = "Network|Sessions")
	FOnBeaversLoginComplete OnLoginComplete;

	UPROPERTY(BlueprintAssignable, Category = "Network|Sessions")
	FOnBeaversCreateSessionComplete OnCreateSessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "Network|Sessions")
	FOnBeaversFindSessionsComplete OnFindSessionsComplete;

	UPROPERTY(BlueprintAssignable, Category = "Network|Sessions")
	FOnBeaversJoinSessionComplete OnJoinSessionComplete;

private:
	void HandleLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);
	void HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void HandleFindSessionsComplete(bool bWasSuccessful);
	void HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	IOnlineSessionPtr SessionInterface;
	TSharedPtr<FOnlineSessionSearch> LastSessionSearch;
	FString PendingLobbyMapPath;

	FDelegateHandle LoginCompleteDelegateHandle;
	FDelegateHandle CreateSessionCompleteDelegateHandle;
	FDelegateHandle FindSessionsCompleteDelegateHandle;
	FDelegateHandle JoinSessionCompleteDelegateHandle;
};