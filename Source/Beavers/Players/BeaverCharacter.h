#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BeaverCharacter.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class BEAVERS_API ABeaverCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABeaverCharacter();

	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

private:
	void HandleMove(const FInputActionValue& Value);
};