#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AnimeLifeHUD.generated.h"

class UTextBlock;

UCLASS()
class ANIMELIFE_API UAnimeLifeHUD : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual void NativeConstruct() override;

    void UpdateStatus(const FString& Status, const FString& Nearby, const FString& Feedback);

private:
    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> StatusText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> NearbyText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> FeedbackText;
};
