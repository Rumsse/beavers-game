#pragma once

#include "CoreMinimal.h"
#include "UITypes.generated.h"

UENUM(BlueprintType)
enum class EUILayer : uint8
{
	Gameplay,
	Minigame,
	Overlay,
	Modal
};

UENUM(BlueprintType)
enum class EUIInputMode : uint8
{
	GameOnly,
	GameAndUI,
	UIOnly
};