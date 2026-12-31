#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "CLPlayerCameraManager.generated.h"

/** Recoil / ADS camera response without Blueprint or external camera-shake assets. */
UCLASS()
class COUNTERLORESTAN_API ACLPlayerCameraManager : public APlayerCameraManager
{
    GENERATED_BODY()
public:
    ACLPlayerCameraManager();
    virtual void UpdateCamera(float DeltaTime) override;

    UFUNCTION(BlueprintCallable) void Kick(float Amount);

private:
    float RecoilOffset = 0.f;
    float FovPunch = 0.f;
};
