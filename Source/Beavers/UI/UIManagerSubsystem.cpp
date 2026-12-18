#include "UI/UIManagerSubsystem.h"
#include "UI/RootLayoutWidget.h"
#include "Blueprint/UserWidget.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void UUIManagerSubsystem::Deinitialize()
{
	ResetAllLayers();
	Super::Deinitialize();
}

void UUIManagerSubsystem::InitializeRootLayout(TSubclassOf<URootLayoutWidget> LayoutClass)
{
	ResetAllLayers();

	APlayerController* PC = ResolvePlayerController();
	if (!PC || !LayoutClass)
	{
		return;
	}

	RootLayout = CreateWidget<URootLayoutWidget>(PC, LayoutClass);
	if (RootLayout)
	{
		RootLayout->AddToViewport(0);
	}

	RefreshInputMode();
}

UUserWidget* UUIManagerSubsystem::SetLayerWidget(EUILayer Layer, TSubclassOf<UUserWidget> WidgetClass, EUIInputMode InputMode)
{
	ClearLayer(Layer);

	if (!WidgetClass)
	{
		return nullptr;
	}

	return MountWidgetToLayer(Layer, WidgetClass, InputMode);
}

UUserWidget* UUIManagerSubsystem::PushModal(TSubclassOf<UUserWidget> WidgetClass, EUIInputMode InputMode)
{
	if (!WidgetClass)
	{
		return nullptr;
	}

	return MountWidgetToLayer(EUILayer::Modal, WidgetClass, InputMode);
}

void UUIManagerSubsystem::PopModal()
{
	FLayerWidgetStack* Stack = ActiveLayers.Find(EUILayer::Modal);
	if (!Stack || Stack->Entries.IsEmpty())
	{
		return;
	}

	const FLayerWidgetEntry TopEntry = Stack->Entries.Pop();
	if (IsValid(TopEntry.Widget))
	{
		TopEntry.Widget->RemoveFromParent();
	}

	RefreshInputMode();
}

void UUIManagerSubsystem::ClearLayer(EUILayer Layer)
{
	if (FLayerWidgetStack* Stack = ActiveLayers.Find(Layer))
	{
		for (const FLayerWidgetEntry& Entry : Stack->Entries)
		{
			if (IsValid(Entry.Widget))
			{
				Entry.Widget->RemoveFromParent();
			}
		}

		Stack->Entries.Empty();
	}

	RefreshInputMode();
}

void UUIManagerSubsystem::ResetAllLayers()
{
	for (TPair<EUILayer, FLayerWidgetStack>& Pair : ActiveLayers)
	{
		for (const FLayerWidgetEntry& Entry : Pair.Value.Entries)
		{
			if (IsValid(Entry.Widget))
			{
				Entry.Widget->RemoveFromParent();
			}
		}
	}

	ActiveLayers.Empty();

	if (IsValid(RootLayout))
	{
		RootLayout->RemoveFromParent();
	}

	RootLayout = nullptr;
	RefreshInputMode();
}

UUserWidget* UUIManagerSubsystem::MountWidgetToLayer(EUILayer Layer, TSubclassOf<UUserWidget> WidgetClass, EUIInputMode InputMode)
{
	if (!IsValid(RootLayout))
	{
		return nullptr;
	}

	APlayerController* PC = ResolvePlayerController();
	UOverlay* Container = RootLayout->GetLayerContainer(Layer);
	if (!PC || !Container)
	{
		return nullptr;
	}

	UUserWidget* NewWidget = CreateWidget<UUserWidget>(PC, WidgetClass);
	if (!NewWidget)
	{
		return nullptr;
	}

	if (UOverlaySlot* OverlaySlot = Container->AddChildToOverlay(NewWidget))
	{
		OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
		OverlaySlot->SetVerticalAlignment(VAlign_Fill);
	}

	FLayerWidgetEntry Entry;
	Entry.Widget = NewWidget;
	Entry.InputMode = InputMode;

	ActiveLayers.FindOrAdd(Layer).Entries.Add(Entry);
	RefreshInputMode();

	return NewWidget;
}

void UUIManagerSubsystem::RefreshInputMode() const
{
	APlayerController* PC = ResolvePlayerController();
	if (!PC)
	{
		return;
	}

	static constexpr EUILayer PriorityOrder[] = {
		EUILayer::Modal,
		EUILayer::Overlay,
		EUILayer::Minigame,
		EUILayer::Gameplay
	};

	EUIInputMode ResolvedMode = EUIInputMode::GameOnly;
	UUserWidget* FocusWidget = nullptr;

	for (const EUILayer Layer : PriorityOrder)
	{
		if (const FLayerWidgetStack* Stack = ActiveLayers.Find(Layer))
		{
			for (int32 i = Stack->Entries.Num() - 1; i >= 0; --i)
			{
				if (IsValid(Stack->Entries[i].Widget))
				{
					ResolvedMode = Stack->Entries[i].InputMode;
					FocusWidget = Stack->Entries[i].Widget;
					goto ApplyMode;
				}
			}
		}
	}

ApplyMode:
	switch (ResolvedMode)
	{
	case EUIInputMode::UIOnly:
		{
			FInputModeUIOnly Mode;
			if (FocusWidget)
			{
				FocusWidget->SetIsFocusable(true);
				Mode.SetWidgetToFocus(FocusWidget->TakeWidget());
			}
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
			PC->SetShowMouseCursor(true);
			break;
		}
	case EUIInputMode::GameAndUI:
		{
			FInputModeGameAndUI Mode;
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			Mode.SetHideCursorDuringCapture(false);
			PC->SetInputMode(Mode);
			PC->SetShowMouseCursor(true);
			break;
		}
	case EUIInputMode::GameOnly:
	default:
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		break;
	}
}

APlayerController* UUIManagerSubsystem::ResolvePlayerController() const
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer)
	{
		return nullptr;
	}

	UWorld* World = LocalPlayer->GetWorld();
	return World ? LocalPlayer->GetPlayerController(World) : nullptr;
}