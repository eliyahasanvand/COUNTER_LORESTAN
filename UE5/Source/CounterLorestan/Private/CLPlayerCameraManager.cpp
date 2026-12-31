#include "CLPlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "CLCharacter.h"

ACLPlayerCameraManager::ACLPlayerCameraManager()
{
    ViewPitchMin = -85.f;
    ViewPitchMax = 85.f;
}

void ACLPlayerCameraManager::Kick(float Amount)
{
    RecoilOffset = FMath::Clamp(RecoilOffset + Amount, 0.f, 6.f);
    FovPunch = FMath::Clamp(FovPunch + Amount * 0.65f, 0.f, 4.f);
}

void ACLPlayerCameraManager::UpdateCamera(float DeltaTime)
{
    Super::UpdateCamera(DeltaTime);
    if (RecoilOffset > 0.f || FovPunch > 0.f)
    {
        CameraCache.POV.Rotation.Pitch += RecoilOffset;
        CameraCache.POV.FOV += FovPunch;
        RecoilOffset = FMath::FInterpTo(RecoilOffset, 0.f, DeltaTime, 12.f);
        FovPunch = FMath::FInterpTo(FovPunch, 0.f, DeltaTime, 10.f);
    }
}
