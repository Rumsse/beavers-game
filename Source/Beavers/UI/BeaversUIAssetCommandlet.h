#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "BeaversUIAssetCommandlet.generated.h"

/**
 * Editor-only commandlet that creates and wires all real, visually editable WBP_* Widget Blueprints in /Game/UI/HUD/.
 * Run via: UnrealEditor-Cmd.exe Beavers.uproject -run=BeaversUIAsset
 */
UCLASS()
class BEAVERS_API UBeaversUIAssetCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UBeaversUIAssetCommandlet();

	virtual int32 Main(const FString& Params) override;
};
