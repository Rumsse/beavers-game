#include "UI/RootLayoutWidget.h"
#include "Components/Overlay.h"

UOverlay* URootLayoutWidget::GetLayerContainer(EUILayer Layer) const
{
	switch (Layer)
	{
	case EUILayer::Gameplay:
		return GameplayLayer;
	case EUILayer::Minigame:
		return MinigameLayer;
	case EUILayer::Overlay:
		return OverlayLayer;
	case EUILayer::Modal:
		return ModalLayer;
	default:
		return nullptr;
	}
}