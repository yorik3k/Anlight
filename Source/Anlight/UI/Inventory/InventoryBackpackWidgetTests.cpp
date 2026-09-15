#if WITH_DEV_AUTOMATION_TESTS
#include "UI/Inventory/InventoryWidget.h"
#include "UI/Inventory/InventoryDragOperation.h"
#include "Components/Inventory/InventoryComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Items/InventoryItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Serialization/BufferArchive.h"
#include "Slate/WidgetRenderer.h"
#include "Slate/UMGDragDropOp.h"
#include "Slate/SObjectWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "Widgets/SVirtualWindow.h"
#include "Layout/WidgetPath.h"
#include "RenderingThread.h"
#include "RHI.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBackpackWidgetTest, "Anlight.BackpackUI.InstalledWidget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBackpackWidgetTest::RunTest(const FString&)
{
	const auto Init = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(false)
		.CreateNavigation(false).CreateAISystem(false);
	auto* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Init);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Player = World->SpawnActor<APlayerController>();
	// A local test player, without opening a viewport or initializing online/input services.
	Player->SetAsLocalPlayerController();
	Player->Player = NewObject<ULocalPlayer>(GEngine);
	Player->Player->PlayerController = Player;
	World->AddController(Player);
	auto* Inv = NewObject<UInventoryComponent>(Player);
	Inv->RegisterComponent();
	auto* Bag = LoadObject<UInventoryItemDefinition>(nullptr, TEXT("/Game/AnlightContent/Items/Backpacks/DA_Backpack_Berkut"));
	auto* Compact = LoadObject<UInventoryItemDefinition>(nullptr, TEXT("/Game/AnlightContent/Items/Backpacks/DA_Backpack_Compact"));
	auto* Raid = LoadObject<UInventoryItemDefinition>(nullptr, TEXT("/Game/AnlightContent/Items/Backpacks/DA_Backpack_Raid"));
	if (!TestNotNull(TEXT("Berkut asset installed"), Bag) || !Compact || !Raid) return false;
	TestEqual(TEXT("Small capacity"), Compact->BackpackColumns * Compact->BackpackRows, 16);
	TestEqual(TEXT("Medium capacity"), Bag->BackpackColumns * Bag->BackpackRows, 24);
	TestEqual(TEXT("Large capacity"), Raid->BackpackColumns * Raid->BackpackRows, 32);
	Inv->AddItemDefinition(Bag, 2);
	Inv->AddItemDefinition(Compact);
	Inv->AddItemDefinition(Raid);
	auto* Food = LoadObject<UInventoryItemDefinition>(nullptr, TEXT("/Game/AnlightContent/Items/Food/DA_EnergyDrink"));
	if (!TestNotNull(TEXT("Sample item"), Food)) return false;
	Inv->AddItemDefinition(Food, 3);
	const int32 InitialWeight = Inv->GetTotalWeightGrams();
	auto* Class = LoadClass<UInventoryWidget>(nullptr, TEXT("/Game/AnlightContent/UI/WBP_Inventory.WBP_Inventory_C"));
	if (!TestNotNull(TEXT("WBP class"), Class)) return false;
	auto* Widget = CreateWidget<UInventoryWidget>(Player, Class);
	if (!TestNotNull(TEXT("Runtime WBP"), Widget)) return false;
	Widget->InitializeInventory(Inv);
	if (!TestNotNull(TEXT("Designer backpack panel bound"), Widget->BackpackPanel.Get()) ||
		!TestNotNull(TEXT("Designer equipment button bound"), Widget->Button_Backpack.Get()) ||
		!TestNotNull(TEXT("Transfer button bound"), Widget->DetailsTransfer.Get())) return false;
	TestEqual(TEXT("No bag: no extra window"), Widget->BackpackPanel->GetVisibility(), ESlateVisibility::Collapsed);
	Widget->SelectItem(EInventoryStorage::Base, 0);
	Widget->Button_Backpack->OnClicked.Broadcast();
	TestTrue(TEXT("Slot click equips backpack"), Inv->HasEquippedBackpack());
	TestEqual(TEXT("Worn bag contributes to carried weight"), Inv->GetTotalWeightGrams(), InitialWeight);
	const FString WeightBeforeTransfer = Widget->portableWeight->GetText().ToString();
	TestEqual(TEXT("Side window appears"), Widget->BackpackPanel->GetVisibility(), ESlateVisibility::Visible);
	if (TestNotNull(TEXT("Equipped image bound"), Widget->BackpackEquippedIcon.Get()))
	{
		TestEqual(TEXT("Equipped icon is visible"), Widget->BackpackEquippedIcon->GetVisibility(), ESlateVisibility::HitTestInvisible);
		TestEqual(TEXT("Equipped icon resource"), Widget->BackpackEquippedIcon->GetBrush().GetResourceObject(), static_cast<UObject*>(Bag->InventoryIcon.Get()));
	}
	const int32 FoodIndex = Inv->GetItems().IndexOfByPredicate([Food](const auto& Item) { return Item.Definition == Food; });
	Widget->SelectItem(EInventoryStorage::Base, FoodIndex);
	Widget->DetailsTransfer->OnClicked.Broadcast();
	TestEqual(TEXT("WBP action transfers into equipped bag"), Inv->GetItemsInStorage(EInventoryStorage::Backpack).Num(), 1);
	TestEqual(TEXT("UI carried weight unchanged after moving cargo to bag"), Widget->portableWeight->GetText().ToString(), WeightBeforeTransfer);
	TestTrue(TEXT("Backpack panel displays cargo weight"), Widget->BackpackCapacity->GetText().ToString().Contains(TEXT("Груз:")));
	Widget->SelectItem(EInventoryStorage::Backpack, 0);
	TestEqual(TEXT("Selection shows correct item in second grid"), Widget->Name->GetText().ToString(), Food->DisplayName.ToString());
	if (!GUsingNullRHI)
	{
		// Render the actual WBP to a texture, without opening/controlling a desktop window.
		auto* Renderer = new FWidgetRenderer(true);
		ON_SCOPE_EXIT { BeginCleanup(Renderer); };
		auto Slate = Widget->TakeWidget();
		auto Render = [&](const TCHAR* File) {
			auto* Target = Renderer->DrawWidget(Slate, FVector2D(1600, 900));
			FlushRenderingCommands();
			FBufferArchive Bytes;
			const FString Path = FPaths::ProjectSavedDir() / TEXT("Screenshots") / File;
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
			return FImageUtils::ExportRenderTarget2DAsPNG(Target, Bytes) && FFileHelper::SaveArrayToFile(Bytes, *Path);
		};
		TestTrue(TEXT("Actual equipped WBP render"), Render(TEXT("Backpacks_Equipped.png")));
		const auto IconSize = Widget->BackpackEquippedIcon->GetCachedGeometry().GetLocalSize();
		TestTrue(TEXT("Equipped icon has nonzero space"), IconSize.X > 1 && IconSize.Y > 1);
		if (IconSize.X <= 1 || IconSize.Y <= 1)
		{
			for (UWidget* Parent = Widget->BackpackEquippedIcon; Parent; Parent = Parent->GetParent())
				AddInfo(FString::Printf(TEXT("Icon layout: %s size=%s desired=%s visibility=%d"), *Parent->GetName(),
					*Parent->GetCachedGeometry().GetLocalSize().ToString(), *Parent->GetDesiredSize().ToString(), (int32)Parent->GetVisibility()));
		}
		const auto MainRect = Widget->InventoryGridViewport->GetCachedGeometry();
		const auto BagRect = Widget->BackpackGridViewport->GetCachedGeometry();
		TestTrue(TEXT("Grids do not overlap"), BagRect.GetAbsolutePosition().X + BagRect.GetAbsoluteSize().X < MainRect.GetAbsolutePosition().X);
		const FVector2D Hit = Widget->BackpackGrid->GetCachedGeometry().LocalToAbsolute(FVector2D(12, 12));
		const FPointerEvent RightClick(0, Hit, Hit, TSet<FKey>{EKeys::RightMouseButton}, EKeys::RightMouseButton, 0, FModifierKeysState());
		Widget->NativeOnPreviewMouseButtonDown(Widget->GetCachedGeometry(), RightClick);
		TestEqual(TEXT("RMB in bag opens actions for bag item"), Widget->ContextMenu->GetVisibility(), ESlateVisibility::Visible);
		TestTrue(TEXT("Menu source is the bag, not a matching main stack"), Widget->SelectedStorage == EInventoryStorage::Backpack);
		Widget->HideContextMenu();
		UDragDropOperation* Drag = nullptr;
		Widget->NativeOnDragDetected(Widget->GetCachedGeometry(), RightClick, Drag);
		if (TestNotNull(TEXT("Drag payload"), Drag))
		{
			auto* RotationDrag = CastChecked<UInventoryDragOperation>(Drag);
			const auto Original = Inv->GetItemsInStorage(EInventoryStorage::Backpack)[0];
			auto SlateDrag = FUMGDragDropOp::New(Drag, 0, Hit, Hit, 1.f, StaticCastSharedRef<SObjectWidget>(Slate));
			auto VirtualWindow = SNew(SVirtualWindow).Size(FVector2D(1600, 900));
			TArray<FWidgetAndPointer> DragPathWidgets;
			DragPathWidgets.Emplace(FArrangedWidget(VirtualWindow, Widget->GetCachedGeometry()));
			DragPathWidgets.Emplace(FArrangedWidget(Slate, Widget->GetCachedGeometry()));
			FWidgetPath DragPath(MakeArrayView(DragPathWidgets));
			FSlateApplication::Get().ProcessReply(DragPath, FReply::Handled().BeginDragDrop(SlateDrag), &DragPath, &RightClick);
			const FKeyEvent RotateKey(EKeys::R, FModifierKeysState(), 0, false, 0, 0);
			TestTrue(TEXT("R is handled during UMG drag"), Widget->NativeOnPreviewKeyDown(Widget->GetCachedGeometry(), RotateKey).IsEventHandled());
			TestEqual(TEXT("R turns preview clockwise"), RotationDrag->PreviewItem.RotationQuarterTurns, 1);
			TestEqual(TEXT("R swaps footprint"), RotationDrag->PreviewItem.Width, Original.Height);
			TestEqual(TEXT("Preview never mutates source before drop"), Inv->GetItemsInStorage(EInventoryStorage::Backpack)[0].RotationQuarterTurns, 0);
			const FKeyEvent RepeatKey(EKeys::R, FModifierKeysState(), 0, true, 0, 0);
			Widget->NativeOnPreviewKeyDown(Widget->GetCachedGeometry(), RepeatKey);
			TestEqual(TEXT("Holding R does not auto-spin"), RotationDrag->PreviewItem.RotationQuarterTurns, 1);
			const auto DropAt = Widget->SlotGrid->GetCachedGeometry().LocalToAbsolute(FVector2D(6 * 72 + 12, 5 * 72 + 12));
			const FPointerEvent DropPointer(0, DropAt, DropAt, TSet<FKey>(), EKeys::LeftMouseButton, 0, FModifierKeysState());
			const FDragDropEvent DropEvent(DropPointer, TSharedPtr<FDragDropOperation>());
			TestTrue(TEXT("Drop on main grid accepted"), Widget->NativeOnDrop(Widget->GetCachedGeometry(), DropEvent, Drag));
			TestEqual(TEXT("Dragging removes item from source bag"), Inv->GetItemsInStorage(EInventoryStorage::Backpack).Num(), 0);
			TestTrue(TEXT("Selection follows transferred instance"), Widget->SelectedStorage == EInventoryStorage::Base);
			TestEqual(TEXT("Dropped item retains rotated footprint"), Widget->GetSelectedStack()->RotationQuarterTurns, 1);
			FSlateApplication::Get().CancelDragDrop();
			TestFalse(TEXT("R outside drag is not consumed"), Widget->NativeOnPreviewKeyDown(Widget->GetCachedGeometry(), RotateKey).IsEventHandled());
			TestTrue(TEXT("Rotated item render"), Render(TEXT("Inventory_Rotated.png")));
			Widget->DetailsTransfer->OnClicked.Broadcast();
			TestEqual(TEXT("Can transfer back using WBP button"), Inv->GetItemsInStorage(EInventoryStorage::Backpack).Num(), 1);
		}
		Widget->BackpackUnequip->OnClicked.Broadcast();
		TestTrue(TEXT("Actual unequipped WBP render"), Render(TEXT("Backpacks_Unequipped.png")));
	}
	else Widget->BackpackUnequip->OnClicked.Broadcast();
	TestFalse(TEXT("Header button unequips"), Inv->HasEquippedBackpack());
	TestEqual(TEXT("Extra window disappears again"), Widget->BackpackPanel->GetVisibility(), ESlateVisibility::Collapsed);
	return true;
}
#endif
