#include "CLAudioManager.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

namespace
{
    // Deterministic noise generator for procedural weapon/impact synthesis.
    struct FNoise
    {
        uint32 State = 0x9E3779B9u;
        float Next()
        {
            State ^= State << 13; State ^= State >> 17; State ^= State << 5;
            return static_cast<float>(static_cast<int32>(State)) / 2147483648.f;
        }
    };

    TArray<uint8> BuildPcm(float Seconds, int32 SampleRate, TFunction<float(float, float, FNoise&)> Sample)
    {
        const int32 Count = FMath::RoundToInt(Seconds * SampleRate);
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(Count * sizeof(int16));
        FNoise Noise;
        int16* Out = reinterpret_cast<int16*>(Bytes.GetData());
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / SampleRate;
            float V = FMath::Clamp(Sample(T, Seconds, Noise), -1.f, 1.f);
            Out[i] = static_cast<int16>(V * 28000.f);
        }
        return Bytes;
    }

    USoundWaveProcedural* MakeWave(UObject* Outer, const TArray<uint8>& Pcm, float Seconds, int32 SampleRate = 22050)
    {
        USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(Outer);
        Wave->NumChannels = 1;
        Wave->SetSampleRate(SampleRate);
        Wave->Duration = Seconds;
        Wave->bLooping = false;
        Wave->QueueAudio(Pcm.GetData(), Pcm.Num());
        return Wave;
    }
}

void UCLAudioManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    RegisterImportedSounds();
}

void UCLAudioManager::RegisterImportedSounds()
{
    // Imported WAV/OGG assets override procedural sounds when present.
    static const TCHAR* Paths[] =
    {
        TEXT("/Game/Audio/Weapons/AK47_Fire.AK47_Fire"),
        TEXT("/Game/Audio/Weapons/M4A1_Fire.M4A1_Fire"),
        TEXT("/Game/Audio/Weapons/Glock_Fire.Glock_Fire"),
        TEXT("/Game/Audio/Weapons/Reload.Reload"),
        TEXT("/Game/Audio/UI/UiClick.UiClick")
    };
    static const TCHAR* Keys[] = { TEXT("AK47"), TEXT("M762"), TEXT("Pistol"), TEXT("Reload"), TEXT("UiClick") };
    for (int32 i = 0; i < UE_ARRAY_COUNT(Paths); ++i)
    {
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, Paths[i]))
        {
            Cache.Add(FName(Keys[i]), S);
        }
    }
}

USoundBase* UCLAudioManager::GetOrCreateSound(FName Key)
{
    if (TObjectPtr<USoundBase>* Found = Cache.Find(Key))
    {
        return *Found;
    }
    USoundBase* S = Synthesize(Key);
    Cache.Add(Key, S);
    return S;
}

USoundBase* UCLAudioManager::Synthesize(FName Key)
{
    const FString K = Key.ToString();
    const int32 SR = 22050;

    if (K.StartsWith(TEXT("Fire_")))
    {
        // Distinct low-frequency punch + broadband crack + decaying tail per weapon.
        const float Bass = K.Contains(TEXT("AK")) ? 115.f : (K.Contains(TEXT("Pistol")) ? 165.f : 135.f);
        const float Dur = K.Contains(TEXT("AK")) ? 0.38f : 0.26f;
        TArray<uint8> Pcm = BuildPcm(Dur, SR, [Bass](float T, float Total, FNoise& N)
        {
            const float Env = FMath::Exp(-T * 19.f);
            const float Body = FMath::Sin(2.f * PI * Bass * T * FMath::Exp(-T * 3.f)) * 0.55f;
            const float Crack = (N.Next() * 2.f - 1.f) * FMath::Exp(-T * 65.f) * 0.85f;
            const float Tail = (N.Next() * 2.f - 1.f) * Env * 0.22f;
            return (Body + Crack + Tail) * FMath::Clamp((Total - T) * 25.f, 0.f, 1.f);
        });
        return MakeWave(this, Pcm, Dur, SR);
    }
    if (K == TEXT("Reload"))
    {
        TArray<uint8> Pcm = BuildPcm(0.24f, SR, [](float T, float, FNoise& N)
        {
            const float Click = (T < 0.05f || (T > 0.12f && T < 0.16f)) ? 1.f : 0.08f;
            return FMath::Sin(2.f * PI * 880.f * T) * Click * FMath::Exp(-T * 14.f) * 0.45f
                 + (N.Next() * 2.f - 1.f) * Click * 0.25f;
        });
        return MakeWave(this, Pcm, 0.24f, SR);
    }
    if (K == TEXT("Impact_Flesh"))
    {
        TArray<uint8> Pcm = BuildPcm(0.12f, SR, [](float T, float, FNoise& N)
        {
            return (N.Next() * 2.f - 1.f) * FMath::Exp(-T * 38.f) * 0.65f
                 + FMath::Sin(2.f * PI * 190.f * T) * FMath::Exp(-T * 45.f) * 0.3f;
        });
        return MakeWave(this, Pcm, 0.12f, SR);
    }
    if (K == TEXT("Impact_World"))
    {
        TArray<uint8> Pcm = BuildPcm(0.18f, SR, [](float T, float, FNoise& N)
        {
            return (N.Next() * 2.f - 1.f) * FMath::Exp(-T * 30.f) * 0.5f
                 + FMath::Sin(2.f * PI * 320.f * T) * FMath::Exp(-T * 28.f) * 0.25f;
        });
        return MakeWave(this, Pcm, 0.18f, SR);
    }
    if (K == TEXT("Footstep"))
    {
        TArray<uint8> Pcm = BuildPcm(0.10f, SR, [](float T, float, FNoise& N)
        {
            return (N.Next() * 2.f - 1.f) * FMath::Exp(-T * 48.f) * 0.30f;
        });
        return MakeWave(this, Pcm, 0.10f, SR);
    }
    if (K == TEXT("Explosion"))
    {
        TArray<uint8> Pcm = BuildPcm(1.1f, SR, [](float T, float, FNoise& N)
        {
            return (N.Next() * 2.f - 1.f) * FMath::Exp(-T * 3.2f) * 0.85f
                 + FMath::Sin(2.f * PI * 48.f * T) * FMath::Exp(-T * 4.f) * 0.6f;
        });
        return MakeWave(this, Pcm, 1.1f, SR);
    }
    // UI click / round start tone
    TArray<uint8> Pcm = BuildPcm(0.16f, SR, [](float T, float, FNoise&)
    {
        return FMath::Sin(2.f * PI * 620.f * T) * FMath::Exp(-T * 20.f) * 0.3f;
    });
    return MakeWave(this, Pcm, 0.16f, SR);
}

void UCLAudioManager::PlayWeaponFire(FName WeaponId, const FVector& Location, float Volume)
{
    const FString W = WeaponId.ToString();
    const FName Key = W.Contains(TEXT("Pistol")) ? TEXT("Pistol")
                    : (W.Contains(TEXT("M762")) || W.Contains(TEXT("M4")) ? TEXT("M762") : TEXT("AK47"));
    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySoundAtLocation(World, GetOrCreateSound(Key), Location, Volume, 1.f, 0.18f);
    }
}

void UCLAudioManager::PlayReload(FName, const FVector& Location)
{
    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySoundAtLocation(World, GetOrCreateSound(TEXT("Reload")), Location, 0.8f);
    }
}

void UCLAudioManager::PlayImpact(const FVector& Location, bool bFlesh)
{
    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySoundAtLocation(World,
            GetOrCreateSound(bFlesh ? TEXT("Impact_Flesh") : TEXT("Impact_World")), Location, 0.75f);
    }
}

void UCLAudioManager::PlayFootstep(const FVector& Location, bool bSprinting)
{
    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySoundAtLocation(World, GetOrCreateSound(TEXT("Footstep")),
            Location, bSprinting ? 0.6f : 0.32f, bSprinting ? 1.2f : 0.9f);
    }
}

void UCLAudioManager::PlayExplosion(const FVector& Location)
{
    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySoundAtLocation(World, GetOrCreateSound(TEXT("Explosion")), Location, 1.f, 1.f, 0.12f);
    }
}

void UCLAudioManager::PlayUiClick()
{
    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySound2D(World, GetOrCreateSound(TEXT("UiClick")), 0.4f);
    }
}

void UCLAudioManager::PlayRoundStart()
{
    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySound2D(World, GetOrCreateSound(TEXT("RoundStart")), 0.65f);
    }
}
