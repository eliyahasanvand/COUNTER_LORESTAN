#include "CLContentRegistry.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"

void UCLContentRegistry::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    const FString ManifestPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("ThirdParty/ASSET_MANIFEST.json"));
    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *ManifestPath))
    {
        UE_LOG(LogTemp, Warning, TEXT("CLContentRegistry: manifest missing at %s"), *ManifestPath);
        return;
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) return;

    const TArray<TSharedPtr<FJsonValue>>* ModelArray = nullptr;
    if (Root->TryGetArrayField(TEXT("models"), ModelArray))
    {
        for (const TSharedPtr<FJsonValue>& Entry : *ModelArray)
        {
            const TSharedPtr<FJsonObject> Obj = Entry->AsObject();
            if (!Obj.IsValid()) continue;
            const FString Name = Obj->GetStringField(TEXT("name"));
            const FString Category = Obj->GetStringField(TEXT("path"));
            // UE5 Interchange imports GLB as /Game/ThirdParty/Models/<Category>/<Name>
            FString Package = FPaths::Combine(TEXT("/Game/ThirdParty/Models"),
                FPaths::GetCleanFilename(FPaths::GetPath(Category)), Name);
            Package.ReplaceInline(TEXT("\\"), TEXT("/"));
            Models.Add(FName(*Name), FSoftObjectPath(Package + TEXT(".") + Name));
        }
    }

    const TArray<TSharedPtr<FJsonValue>>* TexArray = nullptr;
    if (Root->TryGetArrayField(TEXT("textures"), TexArray))
    {
        for (const TSharedPtr<FJsonValue>& Entry : *TexArray)
        {
            const TSharedPtr<FJsonObject> Obj = Entry->AsObject();
            if (!Obj.IsValid()) continue;
            const FString SetName = Obj->GetStringField(TEXT("name"));
            const TSharedPtr<FJsonObject> Maps = Obj->GetObjectField(TEXT("maps"));
            for (const auto& Pair : Maps->Values)
            {
                const FString File = Pair.Value->AsObject()->GetStringField(TEXT("file"));
                const FString Base = FPaths::GetBaseFilename(File);
                const FString Package = FPaths::Combine(TEXT("/Game/ThirdParty/Textures"), SetName, Base);
                Textures.Add(FName(*(SetName + TEXT("_") + Pair.Key)), FSoftObjectPath(Package + TEXT(".") + Base));
            }
        }
    }
    UE_LOG(LogTemp, Log, TEXT("CLContentRegistry: %d models, %d textures indexed"), Models.Num(), Textures.Num());
}

FSoftObjectPath UCLContentRegistry::GetModelPath(FName LogicalName) const
{
    if (const FSoftObjectPath* P = Models.Find(LogicalName)) return *P;
    return FSoftObjectPath();
}

UStaticMesh* UCLContentRegistry::LoadStaticMesh(FName LogicalName) const
{
    if (const FSoftObjectPath* P = Models.Find(LogicalName))
    {
        return Cast<UStaticMesh>(P->TryLoad());
    }
    return nullptr;
}

USkeletalMesh* UCLContentRegistry::LoadSkeletalMesh(FName LogicalName) const
{
    if (const FSoftObjectPath* P = Models.Find(LogicalName))
    {
        return Cast<USkeletalMesh>(P->TryLoad());
    }
    return nullptr;
}

UTexture2D* UCLContentRegistry::LoadTexture(FName SetName, FName MapName) const
{
    if (const FSoftObjectPath* P = Textures.Find(FName(*(SetName.ToString() + TEXT("_") + MapName.ToString()))))
    {
        return Cast<UTexture2D>(P->TryLoad());
    }
    return nullptr;
}

TArray<FName> UCLContentRegistry::GetModelNames() const
{
    TArray<FName> Keys;
    Models.GetKeys(Keys);
    return Keys;
}
