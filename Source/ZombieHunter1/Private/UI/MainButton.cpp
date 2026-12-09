#include "UI/MainButton.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"
void UMainButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (InnerButton)
	{
		InnerButton->OnClicked.AddUniqueDynamic(this, &UMainButton::HandleClicked);
	}
}

void UMainButton::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (Text_Label)
	{
		Text_Label->SetText(Label);
	}

	if (Look == EMainButtonLook::Text)
	{
		return;
	}

	const bool bDanger = (Look == EMainButtonLook::Danger);

	if (InnerButton)
	{
		InnerButton->SetStyle(bDanger ? DangerStyle : BoxedStyle);
	}
	if (Text_Label)
	{
		Text_Label->SetColorAndOpacity(bDanger ? DangerTextColor : BoxedTextColor);
		Text_Label->SetJustification(ETextJustify::Center);
		if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Text_Label->Slot))
		{
			LabelSlot->SetHorizontalAlignment(HAlign_Center);
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UMainButton::HandleClicked()
{
	OnClicked.Broadcast();
}
