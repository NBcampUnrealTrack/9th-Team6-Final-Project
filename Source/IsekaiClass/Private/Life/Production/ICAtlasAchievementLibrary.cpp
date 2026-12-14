// 생활 콘텐츠의 진행 기록을 보고 업적 조건을 평가합니다.
// 작업 전과 후의 상태를 비교해 새로 달성한 업적을 찾는 데 쓰입니다.

#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Data/Rows/Life/ICLifeAchievementRow.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Time/ICTimeSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Life/Production/ICLifeMasterySubsystem.h"

namespace
{
using Obj = TSharedPtr<FJsonObject>;
Obj Parse(const FString& S) { Obj O; FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), O); return O.IsValid()?O:MakeShared<FJsonObject>(); }
FString String(const Obj& O,const FString& K,const FString& Default=FString()) { FString V; return O->TryGetStringField(K,V)?V:Default; }
double Num(const Obj& O,const FString& K,double Default=0) { double V; return O->TryGetNumberField(K,V)?V:Default; }
bool Bool(const Obj& O,const FString& K) { bool V=false;O->TryGetBoolField(K,V);return V; }
FString Encode(const Obj& O) { FString S; FJsonSerializer::Serialize(O.ToSharedRef(),TJsonWriterFactory<>::Create(&S));return S; }
FString Value(const FICAtlasAchievementEvent& E,const FString& K)
{
    if(K==TEXT("targetId"))return E.TargetID.ToString();
    return E.Values.FindRef(K);
}
bool Done(const Obj& C,const Obj& P)
{
    if(Bool(P,TEXT("completed")))return true;
    return Num(P,TEXT("count"))>=Num(C,TEXT("goal"),MAX_int32);
}
bool Filters(const Obj& C,const FICAtlasAchievementEvent& E)
{
    const TSharedPtr<FJsonObject>* F;
    if(!C->TryGetObjectField(TEXT("filters"),F))return true;
    for(const auto& KV:(*F)->Values)
    {
        const FString Actual=Value(E,FString(KV.Key.ToView()));
        if(KV.Key==TEXT("gradeMin"))
        { const FString G=TEXT("CBASR"),Grade=Value(E,TEXT("grade")),Required=KV.Value->AsString();if(Grade.Len()!=1||Required.Len()!=1||!G.Contains(Grade)||!G.Contains(Required)||G.Find(Grade)<G.Find(Required))return false; }
        else if(KV.Key==TEXT("time"))
        { const auto T=KV.Value->AsObject();double M=0;if(!T||!LexTryParseString(M,*Value(E,TEXT("gameMinute"))))return false;const double A=Num(T,TEXT("start")),B=Num(T,TEXT("end"));if(A<B?!(M>=A&&M<B):!(M>=A||M<B))return false; }
        else if(KV.Value->Type==EJson::Object)
        { const auto O=KV.Value->AsObject();double X;if(Actual.IsEmpty()||!LexTryParseString(X,*Actual))return false;if(O->HasField(TEXT("gte"))&&X<Num(O,TEXT("gte")))return false;if(O->HasField(TEXT("lte"))&&X>Num(O,TEXT("lte")))return false; }
        else if(KV.Value->Type==EJson::Boolean) { if(Actual!=(KV.Value->AsBool()?TEXT("true"):TEXT("false")))return false; }
        else if(KV.Value->Type==EJson::Number) { if(Actual.IsEmpty()||FCString::Atod(*Actual)!=KV.Value->AsNumber())return false; }
        else if(Actual!=KV.Value->AsString())return false;
    }
    return true;
}
void Advance(const Obj& C,const Obj& P,const FICAtlasAchievementEvent& E)
{
    if(Bool(P,TEXT("completed")))return;
    const FString Mode=String(C,TEXT("mode"));
    if(Mode==TEXT("all"))
    {
        const TArray<TSharedPtr<FJsonValue>>* Clauses;if(!C->TryGetArrayField(TEXT("clauses"),Clauses))return;
        TArray<TSharedPtr<FJsonValue>> Children;const TArray<TSharedPtr<FJsonValue>>* Old;if(P->TryGetArrayField(TEXT("children"),Old))Children=*Old;
        while(Children.Num()<Clauses->Num())Children.Add(MakeShared<FJsonValueObject>(MakeShared<FJsonObject>()));
        bool Complete=true;int32 Count=0;
        for(int32 I=0;I<Clauses->Num();++I){const auto Child=Children[I]->AsObject(),Clause=(*Clauses)[I]->AsObject();Advance(Clause,Child,E);const bool D=Done(Clause,Child);Complete&=D;Count+=D;}
        P->SetArrayField(TEXT("children"),Children);P->SetNumberField(TEXT("count"),Count);P->SetBoolField(TEXT("completed"),Complete);return;
    }
    if(String(C,TEXT("event"))!=E.Event.ToString())return;
    if(String(C,TEXT("window"))==TEXT("gameDay"))
    {
        const int32 Day=FCString::Atoi(*Value(E,TEXT("gameDay"))),Previous=int32(Num(P,TEXT("day"),-1));if(Day<Previous)return;
        if(Day!=Previous){P->Values.Empty();P->SetNumberField(TEXT("day"),Day);}
    }
    bool Eligible=E.bSuccess&&Filters(C,E);
    const TArray<TSharedPtr<FJsonValue>>* Targets;
    if(C->TryGetArrayField(TEXT("targets"),Targets)&&!Targets->IsEmpty())Eligible&=Targets->ContainsByPredicate([&](const auto& V){return V->AsString()==E.TargetID.ToString();});
    if(!Eligible){if(Mode==TEXT("streak")){P->SetNumberField(TEXT("count"),0);P->RemoveField(TEXT("values"));}return;}
    const FString Metric=String(C,TEXT("metric"),TEXT("one"));
    const double Amount=Metric==TEXT("one")?1:FMath::Max(0.,FCString::Atod(*Value(E,Metric)));
    double Count=Num(P,TEXT("count"));
    if(Mode==TEXT("distinct")||Bool(C,TEXT("uniqueConsecutive")))
    {
        TArray<TSharedPtr<FJsonValue>> Values;const TArray<TSharedPtr<FJsonValue>>* Old;if(P->TryGetArrayField(TEXT("values"),Old))Values=*Old;
        const FString Key=Value(E,String(C,TEXT("distinctBy"),TEXT("targetId")));
        const bool Found=Values.ContainsByPredicate([&](const auto& V){return V->AsString()==Key;});
        if(Key.IsEmpty())return;
        if(Found&&Mode==TEXT("streak")){Values.Empty();Count=0;}
        if(!Found||Mode==TEXT("streak"))Values.Add(MakeShared<FJsonValueString>(Key));
        P->SetArrayField(TEXT("values"),Values);Count=Values.Num();
    }
    else Count=Mode==TEXT("max")?FMath::Max(Count,Amount):Count+Amount;
    const double Goal=Num(C,TEXT("goal"),1);P->SetNumberField(TEXT("count"),FMath::Min(Goal,Count));P->SetBoolField(TEXT("completed"),Count>=Goal);
}
}
void UICAtlasAchievementLibrary::Record(FICWorldState& State,const FICAtlasAchievementEvent& E)
{
    if(!E.ActionID.IsValid()||E.Event.IsNone()||E.TargetID.IsNone()||!(E.Origin==TEXT("direct")||(E.Origin==TEXT("party")&&E.Event==TEXT("monster_defeat"))))return;
    const FString Receipt=E.ActionID.ToString()+TEXT("|")+E.Event.ToString()+TEXT("|")+E.TargetID.ToString()+TEXT("|")+Value(E,TEXT("grade"))+TEXT("|")+Value(E,TEXT("variant"));
    if(State.AchievementEventReceipts.Contains(Receipt))return;
    auto* T=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_LifeAchievement.DT_IC_LifeAchievement"));if(!T)return;
    State.AchievementEventReceipts.Add(Receipt);
    for(FName ID:T->GetRowNames())if(const auto* R=T->FindRow<FICLifeAchievementRow>(ID,TEXT("Atlas event"));R&&!R->ConditionJSON.IsEmpty())
    {const auto P=Parse(State.AchievementProgressJSON.FindRef(ID));Advance(Parse(R->ConditionJSON),P,E);State.AchievementProgressJSON.Add(ID,Encode(P));}
}
FIntPoint UICAtlasAchievementLibrary::Progress(const FICLifeAchievementRow& Row,const FICWorldState& State)
{
    const auto C=Parse(Row.ConditionJSON),P=Parse(State.AchievementProgressJSON.FindRef(Row.AchievementID));
    const TArray<TSharedPtr<FJsonValue>>* Clauses;const int32 Goal=C->TryGetArrayField(TEXT("clauses"),Clauses)?Clauses->Num():int32(Num(C,TEXT("goal"),1));
    return {Bool(P,TEXT("completed"))?Goal:int32(Num(P,TEXT("count"))),Goal};
}
bool UICAtlasAchievementLibrary::ReportEvent(UObject* Context,const FICAtlasAchievementEvent& Event)
{
    auto* W=GEngine?GEngine->GetWorldFromContextObject(Context,EGetWorldErrorMode::ReturnNull):nullptr;auto* GI=W?W->GetGameInstance():nullptr;
    auto* State=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;if(!State||!State->FlushParticipants())return false;
    auto Next=State->ExportState();Record(Next,Event);return State->CommitGameplayTransaction(Next,FGuid::NewGuid());
}

FICAtlasAchievementEvent UICAtlasAchievementLibrary::Make(FGuid Action,FName Event,FName Target,FName Region,int32 Quantity,int32 Grade,double Minute)
{
    FICAtlasAchievementEvent E;E.ActionID=Action;E.Event=Event;E.TargetID=Target;
    E.Values.Add(TEXT("region"),Region.ToString());E.Values.Add(TEXT("sourceRegion"),Region.ToString());
    E.Values.Add(TEXT("quantity"),FString::FromInt(Quantity));E.Values.Add(TEXT("grade"),FString::Chr(TEXT("CBASR")[FMath::Clamp(Grade,0,4)]));
    E.Values.Add(TEXT("gameDay"),FString::FromInt(FMath::FloorToInt(Minute/1440)));E.Values.Add(TEXT("gameMinute"),FString::SanitizeFloat(FMath::Fmod(Minute,1440.)));return E;
}
void UICAtlasAchievementLibrary::ObserveTransaction(FICWorldState& Next,const FICWorldState& Before,FGuid Tx,UGameInstance* GI)
{
    if(!GI||!Next.bPlayerCreated)return;
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* M=GI->GetSubsystem<UICLifeMasterySubsystem>();
    auto* Time=GI->GetSubsystem<UICTimeSubsystem>();if(!D||!M||!Time)return;
    const double Minute=Time->GetClock().GameMinute;
    for(const TCHAR* Track:{TEXT("farm"),TEXT("gather"),TEXT("mine"),TEXT("wood"),TEXT("fish"),TEXT("cook"),TEXT("ranch"),TEXT("breed"),TEXT("sew"),TEXT("carpentry"),TEXT("craft"),TEXT("build")})
    {
        const auto Level=M->Resolve(Next,Track).Level;
        if(Level>M->Resolve(Before,Track).Level){auto E=Make(Tx,TEXT("mastery_level_reached"),Track,NAME_None,1,0,Minute);E.Values.Add(TEXT("level"),FString::FromInt(Level));Record(Next,E);}
    }
    TArray<FName> IDs;D->GetDefinitionIDs(EICDefinitionType::Monster,IDs);FICDefinitionResult Lookup;
    for(FName ID:IDs)if(const auto* Monster=D->Find<FICMonsterRow>(ID,Lookup);Monster&&Monster->PetCodexIndex>=0)
    {
        const int32 Index=Monster->PetCodexIndex;
        if(Next.Codex.UnlockedPets.Contains(Index)&&!Before.Codex.UnlockedPets.Contains(Index))Record(Next,Make(Tx,TEXT("pet_unlocked"),ID,Monster->RegionID,1,0,Minute));
        for(const auto& Pair:Next.Codex.CharacterPets)if(Pair.Value==Index&&(!Before.Codex.CharacterPets.Contains(Pair.Key)||Before.Codex.CharacterPets[Pair.Key]!=Index))
        {auto E=Make(Tx,TEXT("pet_equipped"),ID,Monster->RegionID,1,0,Minute);E.Values.Add(TEXT("wearer"),Pair.Key==UICWorldStateSubsystem::PlayerId()?TEXT("player"):TEXT("companion"));E.Values.Add(TEXT("variant"),TEXT("normal"));Record(Next,E);}
    }
    for(const auto& Pair:Next.Codex.CharacterPets)
    {
        if(Before.Codex.CharacterPets.Contains(Pair.Key)&&Before.Codex.CharacterPets[Pair.Key]==Pair.Value)continue;
        const auto* Pet=Next.Codex.Individuals.Find(Pair.Value);if(!Pet)continue;
        auto E=Make(Tx,TEXT("pet_equipped"),Pet->Monster,Pet->Region,1,0,Minute);
        E.Values.Add(TEXT("wearer"),Pair.Key==UICWorldStateSubsystem::PlayerId()?TEXT("player"):TEXT("companion"));E.Values.Add(TEXT("variant"),Pet->bRare?TEXT("rare"):TEXT("normal"));Record(Next,E);
    }
    for(const auto& Pair:Next.SpawnSlots)
    {
        const auto& Slot=Pair.Value;if(Slot.IncarnationID!=Tx||!Slot.bDefeated||Slot.bRewardPending)continue;
        const auto* Monster=D->Find<FICMonsterRow>(Slot.MonsterID,Lookup);if(!Monster)continue;
        auto E=Make(Tx,TEXT("monster_defeat"),Slot.MonsterID,Monster->RegionID,1,0,Minute);E.Origin=TEXT("party");
        int32 Companions=0;TSet<int32> Pets;
        for(const auto& C:Next.Characters)if(C.Value.Mode==EICCharacterMode::Companion&&C.Value.PartySlot>=0)++Companions;
        for(const auto& Pet:Next.Codex.CharacterPets)if(Pet.Key==UICWorldStateSubsystem::PlayerId()||(Next.Characters.Contains(Pet.Key)&&Next.Characters[Pet.Key].Mode==EICCharacterMode::Companion&&Next.Characters[Pet.Key].PartySlot>=0))Pets.Add(Pet.Value);
        E.Values.Add(TEXT("activeCompanions"),FString::FromInt(Companions));E.Values.Add(TEXT("distinctEquippedPets"),FString::FromInt(Pets.Num()));
        E.Values.Add(TEXT("playerHasPet"),Next.Codex.CharacterPets.Contains(UICWorldStateSubsystem::PlayerId())?TEXT("true"):TEXT("false"));
        if(Slot.bAtlasEncounterTracked)for(const TCHAR* Metric:{TEXT("manualDodges"),TEXT("telegraphHits"),TEXT("potionUses"),TEXT("playerDeaths"),TEXT("partyKnockouts"),TEXT("companionHealsReceived")})
            E.Values.Add(Metric,FString::FromInt(Slot.EncounterCounters.FindRef(Metric)));
        for(const auto& Weapon:Next.Inventory.Equipment)if(!Weapon.IsEmpty())
            if(const auto* Item=D->Find<FICItemRow>(Weapon.ItemID,Lookup);Item&&Item->EquipSlot==EPlayerEquipSlot::Weapon)
                if(const auto* Gear=D->Find<FICEquipmentRow>(Item->EquipmentID,Lookup))
                {E.Values.Add(TEXT("weaponFamily"),StaticEnum<EICWeaponFamily>()->GetNameStringByValue(int64(Gear->WeaponFamily)));E.Values.Add(TEXT("weaponTier"),FString::FromInt(Gear->WeaponTier));E.Values.Add(TEXT("weaponSelfCrafted"),Weapon.bSelfCrafted?TEXT("true"):TEXT("false"));}
        Record(Next,E);
    }
}

void UICAtlasAchievementLibrary::BeginEncounter(UObject* Context,FName Key)
{
    auto* W=Context?Context->GetWorld():nullptr;auto* GI=W?W->GetGameInstance():nullptr;
    auto* State=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;if(!State)return;
    auto Next=State->ExportState();auto* Slot=Next.SpawnSlots.Find(Key);
    if(!Slot||Slot->bDefeated||Slot->bAtlasEncounterTracked)return;
    Slot->bAtlasEncounterTracked=true;Slot->EncounterCounters.Reset();State->ApplyWorldProgress(Next);
}
void UICAtlasAchievementLibrary::CombatMetric(FICWorldState& State,FName Metric)
{
    for(auto& Pair:State.SpawnSlots)if(Pair.Value.bAtlasEncounterTracked&&!Pair.Value.bDefeated)
    {auto& N=Pair.Value.EncounterCounters.FindOrAdd(Metric);N=FMath::Min(N,MAX_int32-1)+1;}
}
void UICAtlasAchievementLibrary::CombatMetric(UObject* Context,FName Metric)
{
    auto* W=Context?Context->GetWorld():nullptr;auto* GI=W?W->GetGameInstance():nullptr;
    auto* State=GI?GI->GetSubsystem<UICWorldStateSubsystem>():nullptr;if(!State)return;
    auto Next=State->ExportState();CombatMetric(Next,Metric);State->ApplyWorldProgress(Next);
}
