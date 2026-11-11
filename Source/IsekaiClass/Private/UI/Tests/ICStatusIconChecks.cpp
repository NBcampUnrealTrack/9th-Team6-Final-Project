#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/Types/ICCharacterStateTypes.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "AssetCompilingManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "RenderingThread.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICStatusIconCheck,"IC.UI.Status.CategoryIcons",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICStatusIconCheck::RunTest(const FString&)
{
    auto* Buff=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Status/T_UI_Buff_Cross.T_UI_Buff_Cross"));
    auto* Debuff=LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Status/T_UI_Debuff_Skull.T_UI_Debuff_Skull"));
    if(!TestNotNull(TEXT("Approved buff texture exists"),Buff)||!TestNotNull(TEXT("Approved debuff texture exists"),Debuff))return false;
    for(auto* Texture:{Buff,Debuff})
    {
        TestEqual(TEXT("HUD texture uses UI group"),Texture->LODGroup,TEXTUREGROUP_UI);
        TestFalse(TEXT("Transparent alpha is preserved"),bool(Texture->CompressionNoAlpha));
    }
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();
    TArray<FName> IDs;Definitions->GetDefinitionIDs(EICDefinitionType::StatusEffect,IDs);
    if(TestTrue(TEXT("Status definition exists"),IDs.Num()>0))
    for(const TCHAR* Name:{TEXT("WBP_IC_PlayerStatus"),TEXT("WBP_IC_CompanionStatus"),TEXT("WBP_IC_CompanionStatusAlternate")})
    {
        const FString Path=FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"),Name,Name);
        auto* Class=LoadClass<UICCharacterStatusWidget>(nullptr,*Path);
        if(!TestNotNull(TEXT("Actual HUD blueprint loads"),Class))continue;
        auto* Card=NewObject<UICCharacterStatusWidget>(GetTransientPackage(),Class);
        Card->Initialize();auto Surface=Card->TakeWidget();
        TestTrue(TEXT("Blueprint inherits buff texture reference"),Card->BuffStatusIcon==Buff);
        TestTrue(TEXT("Blueprint inherits debuff texture reference"),Card->DebuffStatusIcon==Debuff);
        Card->DisplayName=FText::FromString(TEXT("Status icon preview"));
        FICCharacterState State;State.CharacterId=UICWorldStateSubsystem::PlayerId();State.HP=70;State.MaxHP=100;
        State.MP=50;State.MaxMP=100;State.SP=80;State.MaxSP=100;
        for(int32 Index=0;Index<2;++Index)
        {
            auto& Effect=State.Combat.Effects.AddDefaulted_GetRef();
            Effect.InstanceID=FGuid::NewGuid();Effect.EffectID=IDs[0];
            Effect.ExpiresAtPlaySecond=10.;Effect.bHarmful=Index==1;Effect.Stacks=Index==1?3:1;
        }
        FICWorldState World;Card->UpdateVitals(State);Card->UpdateStatusEffects(State,World,Definitions,0.);
        auto* Row=Cast<UHorizontalBox>(Card->GetWidgetFromName(TEXT("StatusEffects")));
        if(!TestNotNull(TEXT("Status row exists"),Row))continue;
        auto Cells=[&]()
        {
            TArray<UUserWidget*> Result;
            for(auto* Child:Row->GetAllChildren())if(auto* Cell=Cast<UUserWidget>(Child))Result.Add(Cell);
            return Result;
        };
        auto Initial=Cells();
        if(!TestEqual(TEXT("Two active effects have separate icons"),Initial.Num(),2))continue;
        auto IconOf=[](UUserWidget* Cell){return CastChecked<UImage>(Cell->GetWidgetFromName(TEXT("IMG_Icon")));};
        TestTrue(TEXT("Harmful effect sorts first and uses purple skull"),IconOf(Initial[0])->GetBrush().GetResourceObject()==Debuff);
        TestTrue(TEXT("Helpful effect uses green cross"),IconOf(Initial[1])->GetBrush().GetResourceObject()==Buff);
        TestEqual(TEXT("Stack count survives icon change"),CastChecked<UTextBlock>(Initial[0]->GetWidgetFromName(TEXT("TXT_Count")))->GetText().ToString(),FString(TEXT("3")));
        for(auto* Cell:Initial)
        {
            TestTrue(TEXT("Icon colors are not tinted"),IconOf(Cell)->GetBrush().TintColor.GetSpecifiedColor().Equals(FLinearColor::White));
            TestEqual(TEXT("Old colored tile is removed"),CastChecked<UBorder>(Cell->GetWidgetFromName(TEXT("Frame")))->GetBrushColor().A,0.f);
            TestFalse(TEXT("Effect tooltip remains available"),Cell->GetToolTipText().IsEmpty());
        }
        if(FSlateApplication::IsInitialized()&&!GUsingNullRHI)
        {
            FAssetCompilingManager::Get().FinishAllCompilation();
            FWidgetRenderer Renderer(true,true);const FIntPoint Size(320,210);
            auto* Target=Renderer.DrawWidget(Surface,FVector2D(Size));
            if(TestNotNull(TEXT("Render HUD status card"),Target))
            {
                FlushRenderingCommands();TArray<FColor> Pixels;FReadSurfaceDataFlags Flags;Flags.SetLinearToGamma(false);
                if(TestTrue(TEXT("Read rendered status card"),Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags)))
                {
                    for(auto& Pixel:Pixels)Pixel.A=255;
                    TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);
                    const FString Folder=FPaths::ProjectSavedDir()/TEXT("StatusIconReview");IFileManager::Get().MakeDirectory(*Folder,true);
                    TestTrue(TEXT("Save status preview"),FFileHelper::SaveArrayToFile(PNG,*(Folder/(FString(Name)+TEXT(".png")))));
                }
            }
        }
        // A reused instance must update its category image, not keep a stale skull.
        State.Combat.Effects[1].bHarmful=false;
        Card->UpdateStatusEffects(State,World,Definitions,1.);
        TestTrue(TEXT("Reused badge changes to cross"),IconOf(Initial[0])->GetBrush().GetResourceObject()==Buff);
        Card->UpdateStatusEffects(State,World,Definitions,11.);
        TestEqual(TEXT("Expired badges are removed"),Cells().Num(),0);
        State.Combat.Effects.Reset();World.Codex.CharacterPets.Add(State.CharacterId,1);World.Codex.PetEssence.Add(1,100);
        Card->UpdateStatusEffects(State,World,Definitions,11.);
        const auto Pet=Cells();
        if(TestEqual(TEXT("Pet buff badge appears"),Pet.Num(),1))TestTrue(TEXT("Pet uses green cross"),IconOf(Pet[0])->GetBrush().GetResourceObject()==Buff);
        State.HP=0;Card->UpdateVitals(State);Card->UpdateStatusEffects(State,World,Definitions,11.);
        TestEqual(TEXT("Downed character hides effects"),Cells().Num(),0);
        Card->ReleaseSlateResources(true);
    }
    auto* World=GI->GetWorld();GI->Shutdown();World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
