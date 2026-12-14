// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
#include "KNUWidgetBuilder.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/Spacer.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/EditableTextBox.h"
#include "Components/WidgetSwitcherSlot.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, KNUDigitalTwinEditor);

namespace KNUBuild
{
	struct FCtx
	{
		UWidgetBlueprint* BP = nullptr;
		UObject* DefaultFont = nullptr;
		int32 AutoIndex = 0;
		FString Error;
	};

	static FLinearColor Hex(const FString& In)
	{
		FString S = In;
		S.RemoveFromStart(TEXT("#"));
		if (S.Len() == 6) S += TEXT("FF");
		const FColor C = FColor::FromHex(S);
		return FLinearColor::FromSRGBColor(C);
	}

	static bool GetHex(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, FLinearColor& Out)
	{
		FString S;
		if (J.IsValid() && J->TryGetStringField(Key, S)) { Out = Hex(S); return true; }
		return false;
	}

	static TArray<double> Nums(const TSharedPtr<FJsonObject>& J, const TCHAR* Key)
	{
		TArray<double> Out;
		if (!J.IsValid() || !J->HasField(Key)) return Out;
		const TSharedPtr<FJsonValue> V = J->TryGetField(Key);
		if (V->Type == EJson::Number) { Out.Add(V->AsNumber()); return Out; }
		if (V->Type == EJson::Array) for (const TSharedPtr<FJsonValue>& E : V->AsArray()) Out.Add(E->AsNumber());
		return Out;
	}

	static bool GetMargin(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, FMargin& Out)
	{
		const TArray<double> N = Nums(J, Key);
		if (N.Num() == 1) { Out = FMargin(N[0]); return true; }
		if (N.Num() == 2) { Out = FMargin(N[0], N[1]); return true; }
		if (N.Num() == 4) { Out = FMargin(N[0], N[1], N[2], N[3]); return true; }
		return false;
	}

	static EHorizontalAlignment HAlign(const FString& S)
	{
		if (S == TEXT("left")) return HAlign_Left;
		if (S == TEXT("center")) return HAlign_Center;
		if (S == TEXT("right")) return HAlign_Right;
		return HAlign_Fill;
	}

	static EVerticalAlignment VAlign(const FString& S)
	{
		if (S == TEXT("top")) return VAlign_Top;
		if (S == TEXT("center")) return VAlign_Center;
		if (S == TEXT("bottom")) return VAlign_Bottom;
		return VAlign_Fill;
	}

	static FSlateBrush Brush(const TSharedPtr<FJsonObject>& J)
	{
		FSlateBrush B;
		B.DrawAs = ESlateBrushDrawType::Box;
		B.TintColor = FSlateColor(FLinearColor::White);
		if (!J.IsValid()) return B;

		FString Draw;
		if (J->TryGetStringField(TEXT("draw"), Draw) && Draw == TEXT("none")) { B.DrawAs = ESlateBrushDrawType::NoDrawType; return B; }

		FLinearColor C;
		if (GetHex(J, TEXT("color"), C)) B.TintColor = FSlateColor(C);

		FString ImagePath;
		if (J->TryGetStringField(TEXT("image"), ImagePath))
		{
			if (UObject* Res = LoadObject<UObject>(nullptr, *ImagePath))
			{
				B.SetResourceObject(Res);
				B.DrawAs = ESlateBrushDrawType::Image;
				if (UTexture2D* T = Cast<UTexture2D>(Res)) B.ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
			}
		}
		const TArray<double> Size = Nums(J, TEXT("size"));
		if (Size.Num() == 2) B.ImageSize = FVector2D(Size[0], Size[1]);
		const TArray<double> Mg = Nums(J, TEXT("margin"));
		if (Mg.Num() == 1) { B.DrawAs = ESlateBrushDrawType::Box; B.Margin = FMargin(Mg[0]); }

		const TArray<double> R = Nums(J, TEXT("radius"));
		FLinearColor OC = FLinearColor::Transparent;
		const bool bOutline = GetHex(J, TEXT("outline"), OC);
		if (R.Num() > 0 || bOutline)
		{
			B.DrawAs = ESlateBrushDrawType::RoundedBox;
			FVector4 Radii(0, 0, 0, 0);
			if (R.Num() == 1) Radii = FVector4(R[0], R[0], R[0], R[0]);
			else if (R.Num() == 4) Radii = FVector4(R[0], R[1], R[2], R[3]);
			double W = 0;
			J->TryGetNumberField(TEXT("outline_width"), W);
			if (bOutline && W <= 0) W = 1;
			B.OutlineSettings = FSlateBrushOutlineSettings(Radii, FSlateColor(OC), (float)W);
			B.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			B.OutlineSettings.bUseBrushTransparency = true;
		}
		return B;
	}

	static FSlateFontInfo Font(const TSharedPtr<FJsonObject>& J, const FCtx& Ctx)
	{
		double Size = 16;
		FString Weight = TEXT("Regular");
		FString Family;
		if (J.IsValid())
		{
			J->TryGetNumberField(TEXT("size"), Size);
			J->TryGetStringField(TEXT("weight"), Weight);
			J->TryGetStringField(TEXT("family"), Family);
		}
		UObject* FontObj = Ctx.DefaultFont;
		if (!Family.IsEmpty()) if (UObject* F = LoadObject<UObject>(nullptr, *Family)) FontObj = F;
		FSlateFontInfo Info(FontObj, (int32)Size, FName(*Weight));
		double Spacing = 0;
		if (J.IsValid() && J->TryGetNumberField(TEXT("spacing"), Spacing)) Info.LetterSpacing = (int32)Spacing;
		return Info;
	}

	static void ApplySlot(UPanelSlot* Slot, const TSharedPtr<FJsonObject>& S)
	{
		if (!Slot || !S.IsValid()) return;
		FMargin Pad;
		FString HA, VA;
		const bool bPad = GetMargin(S, TEXT("padding"), Pad);
		const bool bHA = S->TryGetStringField(TEXT("halign"), HA);
		const bool bVA = S->TryGetStringField(TEXT("valign"), VA);

		if (UCanvasPanelSlot* C = Cast<UCanvasPanelSlot>(Slot))
		{
			const TArray<double> A = Nums(S, TEXT("anchors"));
			if (A.Num() == 4) C->SetAnchors(FAnchors(A[0], A[1], A[2], A[3]));
			else if (A.Num() == 2) C->SetAnchors(FAnchors(A[0], A[1]));
			const TArray<double> O = Nums(S, TEXT("offsets"));
			if (O.Num() == 4) C->SetOffsets(FMargin(O[0], O[1], O[2], O[3]));
			const TArray<double> Al = Nums(S, TEXT("alignment"));
			if (Al.Num() == 2) C->SetAlignment(FVector2D(Al[0], Al[1]));
			bool bAuto = false;
			if (S->TryGetBoolField(TEXT("autosize"), bAuto)) C->SetAutoSize(bAuto);
			double Z = 0;
			if (S->TryGetNumberField(TEXT("z"), Z)) C->SetZOrder((int32)Z);
			return;
		}
		auto BoxSize = [&S](FSlateChildSize& Out) -> bool
		{
			const TSharedPtr<FJsonValue> V = S->TryGetField(TEXT("size"));
			if (!V.IsValid()) return false;
			if (V->Type == EJson::String) { Out = FSlateChildSize(V->AsString() == TEXT("fill") ? ESlateSizeRule::Fill : ESlateSizeRule::Automatic); return true; }
			if (V->Type == EJson::Number) { Out = FSlateChildSize(ESlateSizeRule::Fill); Out.Value = V->AsNumber(); return true; }
			return false;
		};
		if (UVerticalBoxSlot* V = Cast<UVerticalBoxSlot>(Slot))
		{
			if (bPad) V->SetPadding(Pad);
			if (bHA) V->SetHorizontalAlignment(HAlign(HA));
			if (bVA) V->SetVerticalAlignment(VAlign(VA));
			FSlateChildSize Sz; if (BoxSize(Sz)) V->SetSize(Sz);
			return;
		}
		if (UHorizontalBoxSlot* H = Cast<UHorizontalBoxSlot>(Slot))
		{
			if (bPad) H->SetPadding(Pad);
			if (bHA) H->SetHorizontalAlignment(HAlign(HA));
			if (bVA) H->SetVerticalAlignment(VAlign(VA));
			FSlateChildSize Sz; if (BoxSize(Sz)) H->SetSize(Sz);
			return;
		}
		if (UOverlaySlot* O = Cast<UOverlaySlot>(Slot))
		{
			if (bPad) O->SetPadding(Pad);
			if (bHA) O->SetHorizontalAlignment(HAlign(HA));
			if (bVA) O->SetVerticalAlignment(VAlign(VA));
			return;
		}
		if (UBorderSlot* B = Cast<UBorderSlot>(Slot))
		{
			if (bPad) B->SetPadding(Pad);
			if (bHA) B->SetHorizontalAlignment(HAlign(HA));
			if (bVA) B->SetVerticalAlignment(VAlign(VA));
			return;
		}
		if (UButtonSlot* B = Cast<UButtonSlot>(Slot))
		{
			if (bPad) B->SetPadding(Pad);
			if (bHA) B->SetHorizontalAlignment(HAlign(HA));
			if (bVA) B->SetVerticalAlignment(VAlign(VA));
			return;
		}
		if (USizeBoxSlot* B = Cast<USizeBoxSlot>(Slot))
		{
			if (bPad) B->SetPadding(Pad);
			if (bHA) B->SetHorizontalAlignment(HAlign(HA));
			if (bVA) B->SetVerticalAlignment(VAlign(VA));
			return;
		}
		if (UScrollBoxSlot* B = Cast<UScrollBoxSlot>(Slot))
		{
			if (bPad) B->SetPadding(Pad);
			if (bHA) B->SetHorizontalAlignment(HAlign(HA));
			return;
		}
		if (UWidgetSwitcherSlot* B = Cast<UWidgetSwitcherSlot>(Slot))
		{
			if (bPad) B->SetPadding(Pad);
			if (bHA) B->SetHorizontalAlignment(HAlign(HA));
			if (bVA) B->SetVerticalAlignment(VAlign(VA));
			return;
		}
		if (UUniformGridSlot* G = Cast<UUniformGridSlot>(Slot))
		{
			double Row = 0, Col = 0;
			S->TryGetNumberField(TEXT("row"), Row);
			S->TryGetNumberField(TEXT("col"), Col);
			G->SetRow((int32)Row);
			G->SetColumn((int32)Col);
			if (bHA) G->SetHorizontalAlignment(HAlign(HA));
			if (bVA) G->SetVerticalAlignment(VAlign(VA));
			return;
		}
		if (UGridSlot* G = Cast<UGridSlot>(Slot))
		{
			double Row = 0, Col = 0, RS = 1, CS = 1;
			S->TryGetNumberField(TEXT("row"), Row);
			S->TryGetNumberField(TEXT("col"), Col);
			S->TryGetNumberField(TEXT("rowspan"), RS);
			S->TryGetNumberField(TEXT("colspan"), CS);
			G->SetRow((int32)Row); G->SetColumn((int32)Col); G->SetRowSpan((int32)RS); G->SetColumnSpan((int32)CS);
			if (bPad) G->SetPadding(Pad);
			if (bHA) G->SetHorizontalAlignment(HAlign(HA));
			if (bVA) G->SetVerticalAlignment(VAlign(VA));
			return;
		}
	}

	static UClass* ResolveClass(const FString& Type)
	{
		if (Type.StartsWith(TEXT("User:")))
		{
			const FString Path = Type.Mid(5);
			const FString Name = FPackageName::GetLongPackageAssetName(Path);
			if (UWidgetBlueprint* WBP = LoadObject<UWidgetBlueprint>(nullptr, *(Path + TEXT(".") + Name))) return WBP->GeneratedClass;
			return nullptr;
		}
		static const TMap<FString, UClass*> Map = {
			{ TEXT("CanvasPanel"), UCanvasPanel::StaticClass() },
			{ TEXT("VerticalBox"), UVerticalBox::StaticClass() },
			{ TEXT("HorizontalBox"), UHorizontalBox::StaticClass() },
			{ TEXT("Overlay"), UOverlay::StaticClass() },
			{ TEXT("Border"), UBorder::StaticClass() },
			{ TEXT("Button"), UButton::StaticClass() },
			{ TEXT("SizeBox"), USizeBox::StaticClass() },
			{ TEXT("TextBlock"), UTextBlock::StaticClass() },
			{ TEXT("Image"), UImage::StaticClass() },
			{ TEXT("ProgressBar"), UProgressBar::StaticClass() },
			{ TEXT("Spacer"), USpacer::StaticClass() },
			{ TEXT("ScrollBox"), UScrollBox::StaticClass() },
			{ TEXT("UniformGridPanel"), UUniformGridPanel::StaticClass() },
			{ TEXT("GridPanel"), UGridPanel::StaticClass() },
			{ TEXT("WidgetSwitcher"), UWidgetSwitcher::StaticClass() },
			{ TEXT("EditableTextBox"), UEditableTextBox::StaticClass() },
		};
		UClass* const* Found = Map.Find(Type);
		return Found ? *Found : nullptr;
	}

	static void ApplyProps(UWidget* W, const TSharedPtr<FJsonObject>& J, const FCtx& Ctx)
	{
		FString Vis;
		if (J->TryGetStringField(TEXT("visibility"), Vis))
		{
			if (Vis == TEXT("collapsed")) W->SetVisibility(ESlateVisibility::Collapsed);
			else if (Vis == TEXT("hidden")) W->SetVisibility(ESlateVisibility::Hidden);
			else if (Vis == TEXT("hittestinvisible")) W->SetVisibility(ESlateVisibility::HitTestInvisible);
			else if (Vis == TEXT("self")) W->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			else W->SetVisibility(ESlateVisibility::Visible);
		}
		double D;
		if (J->TryGetNumberField(TEXT("opacity"), D)) W->SetRenderOpacity((float)D);
		if (J->TryGetNumberField(TEXT("angle"), D)) W->SetRenderTransformAngle((float)D);
		const TArray<double> Tr = Nums(J, TEXT("translate"));
		if (Tr.Num() == 2) W->SetRenderTranslation(FVector2D(Tr[0], Tr[1]));
		bool bClip = false;
		if (J->TryGetBoolField(TEXT("clip"), bClip) && bClip) W->SetClipping(EWidgetClipping::ClipToBounds);
		bool bEnabled = true;
		if (J->TryGetBoolField(TEXT("enabled"), bEnabled)) W->SetIsEnabled(bEnabled);

		const TSharedPtr<FJsonObject>* Obj = nullptr;
		FMargin M;
		FString S;
		FLinearColor C;

		if (UBorder* B = Cast<UBorder>(W))
		{
			if (J->TryGetObjectField(TEXT("brush"), Obj)) B->SetBrush(Brush(*Obj));
			if (GetMargin(J, TEXT("padding"), M)) B->SetPadding(M);
			if (J->TryGetStringField(TEXT("halign"), S)) B->SetHorizontalAlignment(HAlign(S));
			if (J->TryGetStringField(TEXT("valign"), S)) B->SetVerticalAlignment(VAlign(S));
			if (GetHex(J, TEXT("brush_color"), C)) B->SetBrushColor(C);
		}
		else if (UImage* I = Cast<UImage>(W))
		{
			if (J->TryGetObjectField(TEXT("brush"), Obj)) I->SetBrush(Brush(*Obj));
			if (GetHex(J, TEXT("color"), C)) I->SetColorAndOpacity(C);
		}
		else if (UButton* Btn = Cast<UButton>(W))
		{
			FButtonStyle Style = Btn->GetStyle();
			if (J->TryGetObjectField(TEXT("style"), Obj))
			{
				const TSharedPtr<FJsonObject>* N = nullptr;
				if ((*Obj)->TryGetObjectField(TEXT("normal"), N)) Style.SetNormal(Brush(*N));
				if ((*Obj)->TryGetObjectField(TEXT("hovered"), N)) Style.SetHovered(Brush(*N));
				if ((*Obj)->TryGetObjectField(TEXT("pressed"), N)) Style.SetPressed(Brush(*N));
				if ((*Obj)->TryGetObjectField(TEXT("disabled"), N)) Style.SetDisabled(Brush(*N));
				// 버튼 사운드 (WBP 디자이너의 Style > Sound 항목에 그대로 들어감)
				FString SoundPath;
				if ((*Obj)->TryGetStringField(TEXT("hovered_sound"), SoundPath))
				{
					if (UObject* Snd = LoadObject<UObject>(nullptr, *SoundPath)) { FSlateSound Hs; Hs.SetResourceObject(Snd); Style.SetHoveredSound(Hs); }
				}
				if ((*Obj)->TryGetStringField(TEXT("pressed_sound"), SoundPath))
				{
					if (UObject* Snd = LoadObject<UObject>(nullptr, *SoundPath)) { FSlateSound Ps; Ps.SetResourceObject(Snd); Style.SetPressedSound(Ps); }
				}
			}
			Style.SetNormalPadding(FMargin(0));
			Style.SetPressedPadding(FMargin(0, 1, 0, 0));
			Btn->SetStyle(Style);
			if (GetMargin(J, TEXT("padding"), M))
			{
				// 버튼 내용 여백은 슬롯 패딩으로 처리 (자식 추가 후 적용)
			}
		}
		else if (UEditableTextBox* E = Cast<UEditableTextBox>(W))
		{
			// 입력칸: font / color(글자) / hint / background(brush) / padding
			FEditableTextBoxStyle St = E->GetWidgetStyle();
			const TSharedPtr<FJsonObject>* F = nullptr;
			J->TryGetObjectField(TEXT("font"), F);
			St.TextStyle.SetFont(Font(F ? *F : nullptr, Ctx));
			if (GetHex(J, TEXT("color"), C)) { St.SetForegroundColor(FSlateColor(C)); St.SetFocusedForegroundColor(FSlateColor(C)); }
			if (J->TryGetObjectField(TEXT("background"), Obj))
			{
				const FSlateBrush Bg = Brush(*Obj);
				St.SetBackgroundImageNormal(Bg); St.SetBackgroundImageHovered(Bg); St.SetBackgroundImageFocused(Bg); St.SetBackgroundImageReadOnly(Bg);
				St.SetBackgroundColor(FSlateColor(FLinearColor::White));
			}
			FMargin Pad;
			if (GetMargin(J, TEXT("padding"), Pad)) St.SetPadding(Pad);
			E->SetWidgetStyle(St);
			if (J->TryGetStringField(TEXT("hint"), S)) E->SetHintText(FText::FromString(S));
			if (J->TryGetStringField(TEXT("text"), S)) E->SetText(FText::FromString(S));
		}
		else if (UTextBlock* T = Cast<UTextBlock>(W))
		{
			if (J->TryGetStringField(TEXT("text"), S)) T->SetText(FText::FromString(S));
			const TSharedPtr<FJsonObject>* F = nullptr;
			J->TryGetObjectField(TEXT("font"), F);
			T->SetFont(Font(F ? *F : nullptr, Ctx));
			if (GetHex(J, TEXT("color"), C)) T->SetColorAndOpacity(FSlateColor(C));
			if (J->TryGetStringField(TEXT("justify"), S))
			{
				T->SetJustification(S == TEXT("center") ? ETextJustify::Center : (S == TEXT("right") ? ETextJustify::Right : ETextJustify::Left));
			}
			bool bWrap = false;
			if (J->TryGetBoolField(TEXT("wrap"), bWrap)) T->SetAutoWrapText(bWrap);
			if (J->TryGetObjectField(TEXT("shadow"), Obj))
			{
				const TArray<double> Off = Nums(*Obj, TEXT("offset"));
				if (Off.Num() == 2) T->SetShadowOffset(FVector2D(Off[0], Off[1]));
				FLinearColor SC;
				if (GetHex(*Obj, TEXT("color"), SC)) T->SetShadowColorAndOpacity(SC);
			}
		}
		else if (UProgressBar* P = Cast<UProgressBar>(W))
		{
			if (J->TryGetNumberField(TEXT("percent"), D)) P->SetPercent((float)D);
			if (GetHex(J, TEXT("fill"), C)) P->SetFillColorAndOpacity(C);
			if (J->TryGetObjectField(TEXT("style"), Obj))
			{
				FProgressBarStyle PS = P->GetWidgetStyle();
				const TSharedPtr<FJsonObject>* N = nullptr;
				if ((*Obj)->TryGetObjectField(TEXT("background"), N)) PS.SetBackgroundImage(Brush(*N));
				if ((*Obj)->TryGetObjectField(TEXT("fill"), N)) PS.SetFillImage(Brush(*N));
				PS.SetMarqueeImage(FSlateNoResource());
				P->SetWidgetStyle(PS);
			}
		}
		else if (USizeBox* SB = Cast<USizeBox>(W))
		{
			if (J->TryGetNumberField(TEXT("width"), D)) SB->SetWidthOverride((float)D);
			if (J->TryGetNumberField(TEXT("height"), D)) SB->SetHeightOverride((float)D);
			if (J->TryGetNumberField(TEXT("min_width"), D)) SB->SetMinDesiredWidth((float)D);
			if (J->TryGetNumberField(TEXT("min_height"), D)) SB->SetMinDesiredHeight((float)D);
			if (J->TryGetNumberField(TEXT("max_width"), D)) SB->SetMaxDesiredWidth((float)D);
			if (J->TryGetNumberField(TEXT("max_height"), D)) SB->SetMaxDesiredHeight((float)D);
		}
		else if (USpacer* Sp = Cast<USpacer>(W))
		{
			const TArray<double> Sz = Nums(J, TEXT("size"));
			if (Sz.Num() == 2) Sp->SetSize(FVector2D(Sz[0], Sz[1]));
		}
		else if (UScrollBox* Sc = Cast<UScrollBox>(W))
		{
			if (J->TryGetStringField(TEXT("orientation"), S)) Sc->SetOrientation(S == TEXT("h") ? Orient_Horizontal : Orient_Vertical);
			bool bBar = true;
			if (J->TryGetBoolField(TEXT("scrollbar"), bBar) && !bBar) Sc->SetScrollBarVisibility(ESlateVisibility::Collapsed);
		}
		else if (UUniformGridPanel* U = Cast<UUniformGridPanel>(W))
		{
			if (GetMargin(J, TEXT("slot_padding"), M)) U->SetSlotPadding(M);
			const TArray<double> MC = Nums(J, TEXT("min_cell"));
			if (MC.Num() == 2) { U->SetMinDesiredSlotWidth((float)MC[0]); U->SetMinDesiredSlotHeight((float)MC[1]); }
		}
		else if (UWidgetSwitcher* WS = Cast<UWidgetSwitcher>(W))
		{
			// active 는 자식 추가 후 적용
		}
	}

	static UWidget* Build(const TSharedPtr<FJsonObject>& J, FCtx& Ctx, UPanelWidget* Parent)
	{
		FString Type;
		if (!J->TryGetStringField(TEXT("type"), Type)) { Ctx.Error = TEXT("missing type"); return nullptr; }
		UClass* Cls = ResolveClass(Type);
		if (!Cls) { Ctx.Error = FString::Printf(TEXT("unknown widget type %s"), *Type); return nullptr; }

		FString Name;
		bool bVariable = false;
		if (J->TryGetStringField(TEXT("name"), Name) && !Name.IsEmpty() && !Name.StartsWith(TEXT("_"))) bVariable = true;
		if (Name.IsEmpty()) Name = FString::Printf(TEXT("_%s_%d"), *Type.Replace(TEXT(":"), TEXT("_")).Replace(TEXT("/"), TEXT("_")), ++Ctx.AutoIndex);
		Name = Name.Replace(TEXT("."), TEXT("_"));

		UWidget* W = Ctx.BP->WidgetTree->ConstructWidget<UWidget>(Cls, FName(*Name));
		if (!W) { Ctx.Error = TEXT("ConstructWidget failed"); return nullptr; }
		W->bIsVariable = bVariable;
		Ctx.BP->OnVariableAdded(W->GetFName());
		ApplyProps(W, J, Ctx);

		if (Parent)
		{
			UPanelSlot* Slot = Parent->AddChild(W);
			const TSharedPtr<FJsonObject>* SlotObj = nullptr;
			if (J->TryGetObjectField(TEXT("slot"), SlotObj)) ApplySlot(Slot, *SlotObj);
		}

		const TArray<TSharedPtr<FJsonValue>>* Children = nullptr;
		if (UPanelWidget* Panel = Cast<UPanelWidget>(W))
		{
			if (J->TryGetArrayField(TEXT("children"), Children))
			{
				for (const TSharedPtr<FJsonValue>& C : *Children)
				{
					if (!Build(C->AsObject(), Ctx, Panel)) return nullptr;
				}
			}
			// 버튼/보더 등 단일 자식의 내용 정렬·여백
			FMargin Pad;
			FString HA, VA;
			if (UButton* Btn = Cast<UButton>(W))
			{
				if (UButtonSlot* BS = Btn->GetContentSlot() ? Cast<UButtonSlot>(Btn->GetContentSlot()) : nullptr)
				{
					if (GetMargin(J, TEXT("padding"), Pad)) BS->SetPadding(Pad);
					if (J->TryGetStringField(TEXT("halign"), HA)) BS->SetHorizontalAlignment(HAlign(HA));
					if (J->TryGetStringField(TEXT("valign"), VA)) BS->SetVerticalAlignment(VAlign(VA));
				}
			}
			if (USizeBox* SB = Cast<USizeBox>(W))
			{
				if (USizeBoxSlot* SS = SB->GetContentSlot() ? Cast<USizeBoxSlot>(SB->GetContentSlot()) : nullptr)
				{
					if (J->TryGetStringField(TEXT("halign"), HA)) SS->SetHorizontalAlignment(HAlign(HA));
					if (J->TryGetStringField(TEXT("valign"), VA)) SS->SetVerticalAlignment(VAlign(VA));
				}
			}
			if (UWidgetSwitcher* WS = Cast<UWidgetSwitcher>(W))
			{
				double Active = 0;
				if (J->TryGetNumberField(TEXT("active"), Active)) WS->SetActiveWidgetIndex((int32)Active);
			}
		}
		return W;
	}
}

bool UKNUWidgetBuilder::BuildWidgetBlueprint(const FString& AssetPath, const FString& ParentClass, const FString& JsonSpec, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonSpec);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) { OutError = TEXT("JSON parse failed"); return false; }

	UClass* Parent = LoadObject<UClass>(nullptr, *ParentClass);
	if (!Parent || !Parent->IsChildOf(UUserWidget::StaticClass())) { OutError = FString::Printf(TEXT("parent class not found: %s"), *ParentClass); return false; }

	const FString Name = FPackageName::GetLongPackageAssetName(AssetPath);
	UWidgetBlueprint* BP = LoadObject<UWidgetBlueprint>(nullptr, *(AssetPath + TEXT(".") + Name));
	if (BP)
	{
		// 기존 위젯 트리 제거
		TArray<UWidget*> Old;
		BP->WidgetTree->GetAllWidgets(Old);
		for (UWidget* W : Old)
		{
			W->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		}
		BP->WidgetTree->RootWidget = nullptr;
		if (BP->ParentClass != Parent)
		{
			BP->ParentClass = Parent;
		}
	}
	else
	{
		UPackage* Pkg = CreatePackage(*AssetPath);
		BP = Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(Parent, Pkg, FName(*Name), BPTYPE_Normal,
			UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass(), NAME_None));
		if (!BP) { OutError = TEXT("CreateBlueprint failed"); return false; }
		FAssetRegistryModule::AssetCreated(BP);
	}
	if (!BP->WidgetTree)
	{
		BP->WidgetTree = NewObject<UWidgetTree>(BP, TEXT("WidgetTree"), RF_Transactional);
	}

	KNUBuild::FCtx Ctx;
	Ctx.BP = BP;
	FString FontPath;
	if (Root->TryGetStringField(TEXT("font"), FontPath)) Ctx.DefaultFont = LoadObject<UObject>(nullptr, *FontPath);

	const TSharedPtr<FJsonObject>* Tree = nullptr;
	if (!Root->TryGetObjectField(TEXT("tree"), Tree)) { OutError = TEXT("missing tree"); return false; }
	UWidget* RootWidget = KNUBuild::Build(*Tree, Ctx, nullptr);
	if (!RootWidget) { OutError = Ctx.Error; return false; }
	BP->WidgetTree->RootWidget = RootWidget;

	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);
	BP->MarkPackageDirty();
	return true;
}

bool UKNUWidgetBuilder::BuildCompositeFont(const FString& AssetPath, const TArray<FString>& TypefaceNames, const TArray<UFontFace*>& Faces)
{
	if (TypefaceNames.Num() != Faces.Num() || Faces.Num() == 0) return false;
	const FString Name = FPackageName::GetLongPackageAssetName(AssetPath);
	UFont* Font = LoadObject<UFont>(nullptr, *(AssetPath + TEXT(".") + Name));
	if (!Font)
	{
		UPackage* Pkg = CreatePackage(*AssetPath);
		Font = NewObject<UFont>(Pkg, FName(*Name), RF_Public | RF_Standalone | RF_Transactional);
		FAssetRegistryModule::AssetCreated(Font);
	}
	Font->FontCacheType = EFontCacheType::Runtime;
	FCompositeFont& CF = Font->GetMutableInternalCompositeFont();
	CF.DefaultTypeface.Fonts.Reset();
	for (int32 i = 0; i < Faces.Num(); ++i)
	{
		FTypefaceEntry& E = CF.DefaultTypeface.Fonts.Add_GetRef(FTypefaceEntry(FName(*TypefaceNames[i])));
		E.Font = FFontData(Faces[i]);
	}
	Font->PostEditChange();
	Font->MarkPackageDirty();
	return true;
}
// [AI] 끝
