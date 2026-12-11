#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Network/MultiplayerSessionsSubsystem.h"
#include "ServerRowWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnServerRowJoinClicked, int32, SessionIndex);

UCLASS()
class BEAVERS_API UServerRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FServerInfo& ServerInfo);

	UPROPERTY(BlueprintAssignable, Category = "UI|ServerBrowser")
	FOnServerRowJoinClicked OnJoinClicked;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ServerNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PlayersText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PingText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> JoinButton;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PrivacyText;

private:
	UFUNCTION()
	void HandleJoinClicked();

	int32 SessionIndex = -1;
};