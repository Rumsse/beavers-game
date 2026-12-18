#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/UITypes.h"
#include "RootLayoutWidget.generated.h"

class UOverlay;

UCLASS()
class BEAVERS_API URootLayoutWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UOverlay* GetLayerContainer(EUILayer Layer) const;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UOverlay> GameplayLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UOverlay> MinigameLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UOverlay> OverlayLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UOverlay> ModalLayer;
};