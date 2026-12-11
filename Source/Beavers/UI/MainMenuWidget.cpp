#include "UI/MainMenuWidget.h"
#include "UI/ServerRowWidget.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"

void UMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsFocusable(true);

	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(true);
	}

	if (HostButton)
	{
		HostButton->OnClicked.AddDynamic(this, &ThisClass::HandleHostClicked);
	}

	if (RefreshButton)
	{
		RefreshButton->OnClicked.AddDynamic(this, &ThisClass::HandleRefreshClicked);
	}

	if (PasswordCheckBox)
	{
		PasswordCheckBox->OnCheckStateChanged.AddDynamic(this, &ThisClass::HandlePasswordCheckChanged);
		HandlePasswordCheckChanged(PasswordCheckBox->IsChecked());
	}

	if (ConfirmPasswordButton)
	{
		ConfirmPasswordButton->OnClicked.AddDynamic(this, &ThisClass::HandleConfirmPasswordClicked);
	}

	if (CancelPasswordButton)
	{
		CancelPasswordButton->OnClicked.AddDynamic(this, &ThisClass::HandleCancelPasswordClicked);
	}

	ClosePasswordPopup();

	if (UGameInstance* GI = GetGameInstance())
	{
		SessionsSubsystem = GI->GetSubsystem<UMultiplayerSessionsSubsystem>();
	}

	if (!SessionsSubsystem)
	{
		SetButtonsEnabled(false);
		SetStatusText(TEXT("Error: Sessions subsystem not found."));
		return;
	}

	SessionsSubsystem->OnLoginComplete.AddDynamic(this, &ThisClass::HandleLoginComplete);
	SessionsSubsystem->OnCreateSessionComplete.AddDynamic(this, &ThisClass::HandleCreateSessionComplete);
	SessionsSubsystem->OnFindSessionsComplete.AddDynamic(this, &ThisClass::HandleFindSessionsComplete);
	SessionsSubsystem->OnJoinSessionComplete.AddDynamic(this, &ThisClass::HandleJoinSessionComplete);

	SetButtonsEnabled(false);
	SetStatusText(TEXT("Logging in to EOS..."));
	SessionsSubsystem->Login();
}

void UMainMenuWidget::NativeDestruct()
{
	if (HostButton)
	{
		HostButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleHostClicked);
	}

	if (RefreshButton)
	{
		RefreshButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleRefreshClicked);
	}

	if (PasswordCheckBox)
	{
		PasswordCheckBox->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandlePasswordCheckChanged);
	}

	if (ConfirmPasswordButton)
	{
		ConfirmPasswordButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleConfirmPasswordClicked);
	}

	if (CancelPasswordButton)
	{
		CancelPasswordButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleCancelPasswordClicked);
	}

	if (SessionsSubsystem)
	{
		SessionsSubsystem->OnLoginComplete.RemoveDynamic(this, &ThisClass::HandleLoginComplete);
		SessionsSubsystem->OnCreateSessionComplete.RemoveDynamic(this, &ThisClass::HandleCreateSessionComplete);
		SessionsSubsystem->OnFindSessionsComplete.RemoveDynamic(this, &ThisClass::HandleFindSessionsComplete);
		SessionsSubsystem->OnJoinSessionComplete.RemoveDynamic(this, &ThisClass::HandleJoinSessionComplete);
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}

	Super::NativeDestruct();
}

void UMainMenuWidget::HandleHostClicked()
{
	if (!SessionsSubsystem)
	{
		return;
	}

	const FString ServerName = ServerNameInput ? ServerNameInput->GetText().ToString().TrimStartAndEnd() : FString();
	if (ServerName.IsEmpty())
	{
		SetStatusText(TEXT("Please enter a room name!"));
		return;
	}

	FString Password;
	if (PasswordCheckBox && PasswordCheckBox->IsChecked())
	{
		Password = PasswordInput ? PasswordInput->GetText().ToString().TrimStartAndEnd() : FString();
		if (Password.IsEmpty())
		{
			SetStatusText(TEXT("Please enter a password or uncheck password protection."));
			return;
		}
	}

	SetButtonsEnabled(false);
	SetStatusText(TEXT("Creating session..."));
	SessionsSubsystem->CreateSession(MaxPlayers, ServerName, Password, LobbyMapPath);
}

void UMainMenuWidget::HandleRefreshClicked()
{
	if (!SessionsSubsystem)
	{
		return;
	}

	SetButtonsEnabled(false);
	if (ServerListBox)
	{
		ServerListBox->ClearChildren();
	}

	SetStatusText(TEXT("Searching for servers..."));
	SessionsSubsystem->FindSessions();
}

void UMainMenuWidget::HandleJoinRowClicked(int32 SessionIndex)
{
	if (!SessionsSubsystem)
	{
		return;
	}

	const FServerInfo* TargetServer = CachedFoundSessions.FindByPredicate([SessionIndex](const FServerInfo& Info)
	{
		return Info.SessionIndex == SessionIndex;
	});

	if (TargetServer && TargetServer->bIsPasswordProtected)
	{
		OpenPasswordPopup(SessionIndex);
		return;
	}

	SetButtonsEnabled(false);
	SetStatusText(TEXT("Joining session..."));
	SessionsSubsystem->JoinSessionByIndex(SessionIndex);
}

void UMainMenuWidget::HandlePasswordCheckChanged(bool bIsChecked)
{
	if (PasswordInput)
	{
		PasswordInput->SetVisibility(bIsChecked ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bIsChecked)
		{
			PasswordInput->SetText(FText::GetEmpty());
		}
	}
}

void UMainMenuWidget::OpenPasswordPopup(int32 SessionIndex)
{
	PendingJoinSessionIndex = SessionIndex;

	if (PopupPasswordInput)
	{
		PopupPasswordInput->SetText(FText::GetEmpty());
		PopupPasswordInput->SetKeyboardFocus();
	}

	if (PopupErrorText)
	{
		PopupErrorText->SetText(FText::GetEmpty());
	}

	if (PasswordPopupPanel)
	{
		PasswordPopupPanel->SetVisibility(ESlateVisibility::Visible);
	}
}

void UMainMenuWidget::ClosePasswordPopup()
{
	PendingJoinSessionIndex = INDEX_NONE;

	if (PasswordPopupPanel)
	{
		PasswordPopupPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMainMenuWidget::HandleConfirmPasswordClicked()
{
	if (!SessionsSubsystem || PendingJoinSessionIndex == INDEX_NONE)
	{
		ClosePasswordPopup();
		return;
	}

	const FServerInfo* TargetServer = CachedFoundSessions.FindByPredicate([this](const FServerInfo& Info)
	{
		return Info.SessionIndex == PendingJoinSessionIndex;
	});

	if (!TargetServer)
	{
		ClosePasswordPopup();
		SetStatusText(TEXT("Session no longer available. Refresh the list."));
		return;
	}

	const FString EnteredPassword = PopupPasswordInput ? PopupPasswordInput->GetText().ToString().TrimStartAndEnd() : FString();
	if (EnteredPassword != TargetServer->ServerPassword)
	{
		if (PopupErrorText)
		{
			PopupErrorText->SetText(FText::FromString(TEXT("Incorrect password!")));
		}
		SetStatusText(TEXT("Incorrect password!"));
		return;
	}

	const int32 IndexToJoin = PendingJoinSessionIndex;
	ClosePasswordPopup();

	SetButtonsEnabled(false);
	SetStatusText(TEXT("Joining session..."));
	SessionsSubsystem->JoinSessionByIndex(IndexToJoin);
}

void UMainMenuWidget::HandleCancelPasswordClicked()
{
	ClosePasswordPopup();
}

void UMainMenuWidget::HandleLoginComplete(bool bWasSuccessful)
{
	if (bWasSuccessful)
	{
		SetButtonsEnabled(true);
		SetStatusText(TEXT("Online (EOS). Ready to play."));
	}
	else
	{
		SetButtonsEnabled(false);
		SetStatusText(TEXT("EOS Login failed. Check Output Log."));
	}
}

void UMainMenuWidget::HandleCreateSessionComplete(bool bWasSuccessful)
{
	if (!bWasSuccessful)
	{
		SetButtonsEnabled(true);
		SetStatusText(TEXT("Failed to create session."));
	}
}

void UMainMenuWidget::HandleFindSessionsComplete(bool bWasSuccessful, const TArray<FServerInfo>& FoundSessions)
{
	SetButtonsEnabled(true);
	CachedFoundSessions = FoundSessions;

	if (!bWasSuccessful)
	{
		CachedFoundSessions.Empty();
		SetStatusText(TEXT("Failed to search sessions."));
		return;
	}

	if (!ServerListBox || !ServerRowClass)
	{
		SetStatusText(TEXT("UI Error: ServerRowClass not assigned."));
		return;
	}

	ServerListBox->ClearChildren();

	if (FoundSessions.IsEmpty())
	{
		SetStatusText(TEXT("No active servers found."));
		return;
	}

	for (const FServerInfo& Info : FoundSessions)
	{
		if (UServerRowWidget* Row = CreateWidget<UServerRowWidget>(this, ServerRowClass))
		{
			Row->Setup(Info);
			Row->OnJoinClicked.AddDynamic(this, &ThisClass::HandleJoinRowClicked);
			ServerListBox->AddChild(Row);
		}
	}

	SetStatusText(FString::Printf(TEXT("Found %d server(s)."), FoundSessions.Num()));
}

void UMainMenuWidget::HandleJoinSessionComplete(bool bWasSuccessful)
{
	if (!bWasSuccessful)
	{
		SetButtonsEnabled(true);
		SetStatusText(TEXT("Failed to join session."));
	}
}

void UMainMenuWidget::SetButtonsEnabled(bool bEnabled)
{
	if (HostButton)
	{
		HostButton->SetIsEnabled(bEnabled);
	}

	if (RefreshButton)
	{
		RefreshButton->SetIsEnabled(bEnabled);
	}
}

void UMainMenuWidget::SetStatusText(const FString& Message)
{
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(Message));
	}
}