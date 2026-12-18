#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/UITypes.h"
#include "UIManagerSubsystem.generated.h"

class URootLayoutWidget;
class UUserWidget;

USTRUCT()
struct FLayerWidgetEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UUserWidget> Widget;

	EUIInputMode InputMode = EUIInputMode::GameOnly;
};

USTRUCT()
struct FLayerWidgetStack
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FLayerWidgetEntry> Entries;
};

UCLASS()
class BEAVERS_API UUIManagerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "UI|Manager")
	void InitializeRootLayout(TSubclassOf<URootLayoutWidget> LayoutClass);

	UFUNCTION(BlueprintCallable, Category = "UI|Manager")
	UUserWidget* SetLayerWidget(EUILayer Layer, TSubclassOf<UUserWidget> WidgetClass, EUIInputMode InputMode = EUIInputMode::GameOnly);

	UFUNCTION(BlueprintCallable, Category = "UI|Manager")
	UUserWidget* PushModal(TSubclassOf<UUserWidget> WidgetClass, EUIInputMode InputMode = EUIInputMode::UIOnly);

	UFUNCTION(BlueprintCallable, Category = "UI|Manager")
	void PopModal();

	UFUNCTION(BlueprintCallable, Category = "UI|Manager")
	void ClearLayer(EUILayer Layer);

	UFUNCTION(BlueprintCallable, Category = "UI|Manager")
	void ResetAllLayers();

private:
	UUserWidget* MountWidgetToLayer(EUILayer Layer, TSubclassOf<UUserWidget> WidgetClass, EUIInputMode InputMode);
	void RefreshInputMode() const;
	APlayerController* ResolvePlayerController() const;

	UPROPERTY()
	TObjectPtr<URootLayoutWidget> RootLayout;

	UPROPERTY()
	TMap<EUILayer, FLayerWidgetStack> ActiveLayers;
};