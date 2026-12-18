#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AnimeLifeHUD.generated.h"

class UTextBlock;
class UProgressBar;

UCLASS()
class ANIMELIFE_API UAnimeLifeHUD : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual TSharedRef<SWidget> RebuildWidget() override;

    void UpdateStatus(const FString& Status, const FString& Nearby, const FString& Feedback, int32 Energy);

private:
    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> StatusText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> NearbyText;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> FeedbackText;

    UPROPERTY(Transient)
    TObjectPtr<UProgressBar> EnergyBar;
};
