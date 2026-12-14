#include "ICGraphAuditCommandlet.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Misc/FileHelper.h"

UICGraphAuditCommandlet::UICGraphAuditCommandlet()
{
    IsEditor=true;
    IsClient=IsServer=false;
    LogToConsole=true;
}

int32 UICGraphAuditCommandlet::Main(const FString& Params)
{
    IAssetRegistry& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    Registry.SearchAllAssets(true);
    FARFilter Filter;
    Filter.PackagePaths.Add(TEXT("/Game"));
    Filter.bRecursivePaths=Filter.bRecursiveClasses=true;
    Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());
    Filter.ClassPaths.Add(UWorld::StaticClass()->GetClassPathName());
    TArray<FAssetData> Assets;
    Registry.GetAssets(Filter,Assets);
    Assets.Sort([](const FAssetData& A,const FAssetData& B){return A.PackageName.LexicalLess(B.PackageName);});
    const bool Maps=Params.Contains(TEXT("MapsOnly"));
    const FString Path=FPaths::ProjectIntermediateDir()/(Maps?TEXT("LevelGraphs.tsv"):TEXT("BlueprintGraphs.tsv"));
    FString Rows;
    int32 Count=0;
    for(const FAssetData& Item:Assets)
    {
        const FString Name=Item.PackageName.ToString();
        if((Item.AssetClassPath==UWorld::StaticClass()->GetClassPathName())!=Maps) continue;
        if(Maps && !Name.EndsWith(TEXT("/L_Title")) && !Name.EndsWith(TEXT("/L_NewOpenWorld_WP"))) continue;
        UE_LOG(LogTemp,Display,TEXT("GraphAudit %d %s"),++Count,*Name);
        UObject* Object=Item.GetAsset();
        UBlueprint* BP=Cast<UBlueprint>(Object);
        // true는 빈 레벨 블루프린트를 새로 만들지 않는 옵션입니다.
        if(UWorld* W=Cast<UWorld>(Object))
            if(W->PersistentLevel) BP=W->PersistentLevel->GetLevelScriptBlueprint(true);
        Rows+=Name+TEXT("\t")+Item.AssetClassPath.GetAssetName().ToString()+TEXT("\t")+(BP?GetPathNameSafe(BP->ParentClass.Get()):Object?TEXT("NONE"):TEXT("FAILED"))+TEXT("\n");
        if(BP)
        {
            TArray<UEdGraph*> Graphs;
            BP->GetAllGraphs(Graphs);
            TSet<UEdGraph*> Seen;
            for(UEdGraph* G:Graphs)
            {
                if(!G || Seen.Contains(G)) continue;
                Seen.Add(G);
                Rows+=TEXT("G\t")+G->GetPathName(BP)+TEXT("\t")+G->GetClass()->GetName()+TEXT("\n");
                for(UEdGraphNode* N:G->Nodes)
                {
                    if(!N) continue;
                    FString Title=N->GetNodeTitle(ENodeTitleType::ListView).ToString();
                    Title.ReplaceInline(TEXT("\n"),TEXT(" "));
                    Title.ReplaceInline(TEXT("\r"),TEXT(" "));
                    Title.ReplaceInline(TEXT("\t"),TEXT(" "));
                    Rows+=TEXT("N\t")+N->GetName()+TEXT("\t")+N->GetClass()->GetName()+TEXT("\t")+Title+TEXT("\t")+(N->IsNodeEnabled()?TEXT("1"):TEXT("0"));
                    //  기록할 때 실행 핀과 데이터 핀을 구분해 기본 이벤트와 실행 흐름을 구별합니다.
                    for(UEdGraphPin* P:N->Pins)
                        if(P && P->Direction==EGPD_Output)
                            for(UEdGraphPin* Other:P->LinkedTo)
                                if(Other && Other->GetOwningNode())
                                    Rows+=TEXT("\t")+P->PinType.PinCategory.ToString()+TEXT(":")+Other->GetOwningNode()->GetName();
                    Rows+=TEXT("\n");
                }
            }
        }
        if(Count%100==0) CollectGarbage(RF_NoFlags);
    }
    return FFileHelper::SaveStringToFile(Rows,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)?0:1;
}
