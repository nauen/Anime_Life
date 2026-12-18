#include "AnimeLifeHUD.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

TSharedRef<SWidget> UAnimeLifeHUD::RebuildWidget()
{
    // Build the native tree before UUserWidget creates its Slate representation.
    // Rebuilding an existing widget must not create another set of controls.
    if (!WidgetTree || WidgetTree->RootWidget) return Super::RebuildWidget();

    UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDCanvas"));
    WidgetTree->RootWidget = Canvas;
    Canvas->SetVisibility(ESlateVisibility::HitTestInvisible);

    UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HUDPanel"));
    Panel->SetBrushColor(FLinearColor(0.025f, 0.035f, 0.085f, 0.82f));
    Panel->SetPadding(FMargin(18.f, 14.f));
    UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(Panel);
    PanelSlot->SetPosition(FVector2D(24.f, 24.f));
    PanelSlot->SetSize(FVector2D(500.f, 225.f));

    UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HUDStack"));
    Panel->SetContent(Stack);

    StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Status"));
    StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.95f, 1.f)));
    StatusText->SetAutoWrapText(true);
    Stack->AddChildToVerticalBox(StatusText);

    EnergyBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("EnergyBar"));
    EnergyBar->SetPercent(1.f);
    EnergyBar->SetFillColorAndOpacity(FLinearColor(0.27f, 0.85f, 0.66f));
    Stack->AddChildToVerticalBox(EnergyBar);

    NearbyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Nearby"));
    NearbyText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.87f, 0.55f)));
    NearbyText->SetAutoWrapText(true);
    Stack->AddChildToVerticalBox(NearbyText);

    FeedbackText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Feedback"));
    FeedbackText->SetColorAndOpacity(FSlateColor(FLinearColor(0.55f, 1.f, 0.75f)));
    FeedbackText->SetAutoWrapText(true);
    Stack->AddChildToVerticalBox(FeedbackText);
    return Super::RebuildWidget();
}

void UAnimeLifeHUD::UpdateStatus(const FString& Status, const FString& Nearby, const FString& Feedback, int32 Energy)
{
    if (StatusText) StatusText->SetText(FText::FromString(Status));
    if (NearbyText) NearbyText->SetText(FText::FromString(Nearby));
    if (FeedbackText) FeedbackText->SetText(FText::FromString(Feedback));
    if (EnergyBar) EnergyBar->SetPercent(FMath::Clamp(Energy / 100.f, 0.f, 1.f));
}
