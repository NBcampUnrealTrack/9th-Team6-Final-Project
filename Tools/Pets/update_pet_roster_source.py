from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def edit(rel, fn):
 p=ROOT/rel; s=p.read_text(encoding='utf-8-sig'); p.write_text(fn(s),encoding='utf-8')
def section(s,start,end,new):
 a=s.index(start); b=s.index(end,a); return s[:a]+new+'\n\n'+s[b:]
base='Source/IsekaiClass/'
edit(base+'Private/Codex/ICCodexSubsystem.cpp',lambda s:s.replace('(Codex.UnlockedPets.Contains(Index)||GetPetEssence(Index)>=EssenceRequired)','Codex.UnlockedPets.Contains(Index)').replace('for(const auto* Pet:PetDefinitions())IDs.Add','for(const auto* Pet:PetSpecies())IDs.Add').replace('if(!IsPetUnlocked(Index)||','if(Index<1000||!IsPetUnlocked(Index)||').replace('TArray<FName> UICCodexSubsystem::GetPetIDs() const','TArray<const FICMonsterRow*> UICCodexSubsystem::PetSpecies() const\n{auto Rows=PetDefinitions();Rows.RemoveAll([](const auto* R){return R->PetCodexIndex>=1000;});return Rows;}\nTArray<FName> UICCodexSubsystem::GetPetIDs() const'))
edit(base+'Private/Life/Production/ICAtlasAchievementLibrary.cpp',lambda s:s.replace('&&!Before.Codex.UnlockedPets.Contains(Index)&&Before.Codex.PetEssence.FindRef(Index)<100','&&!Before.Codex.UnlockedPets.Contains(Index)'))
for f in ['Private/Combat/Party/ICPartyStatus.cpp','Private/UI/Gameplay/ICCharacterStatusWidget.cpp']:
 edit(base+f,lambda s:s.replace('W.Codex.UnlockedPets.Contains(*Pet)||W.Codex.Individuals.Contains(*Pet)||W.Codex.PetEssence.FindRef(*Pet)>=100','W.Codex.Individuals.Contains(*Pet)').replace('World.Codex.UnlockedPets.Contains(*Pet)||World.Codex.Individuals.Contains(*Pet)||World.Codex.PetEssence.FindRef(*Pet)>=100','World.Codex.Individuals.Contains(*Pet)'))

def activity(s):
 s=s.replace('#include "Inventory/Components/ICInventoryComponent.h"','#include "Inventory/Components/ICInventoryComponent.h"\n#include "UI/Framework/ICText.h"')
 s=s.replace('if (!Busy.Contains(Pet->PetCodexIndex)', 'if (Pet->PetCodexIndex>=1000 && !Busy.Contains(Pet->PetCodexIndex)')
 s=section(s,'FICPetIndividual UICPetActivitySubsystem::Generate(', 'bool UICPetActivitySubsystem::StartBreeding(',r'''FICPetIndividual UICPetActivitySubsystem::Generate(const FICPetIndividual& A, const FICPetIndividual& B,
    const FICPetActivityRow& Rule, FName Region) const
{
    auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    const auto* MA=D->Find<FICMonsterRow>(A.Monster,R);const auto* MB=D->Find<FICMonsterRow>(B.Monster,R);
    if(!MA||!MB)return {};
    const auto& Body=FMath::RandBool()?A:B;
    FICPetIndividual Child=Body;Child.Name.Reset();Child.Region=Region;Child.bAtlasPermanent=true;Child.bGenetic=true;
    Child.Genes=FIntVector::ZeroValue;Child.BossColor.Reset();Child.InheritedStats.Reset();Child.ExpiresAtMinute=0;
    const auto& Color=FMath::RandBool()?A:B;const auto& Face=FMath::RandBool()?A:B;
    // Tiny dragon UV layouts are shared. Different boss rigs retain the body donor's skin.
    const bool Shared=MA->Kind==EICMonsterKind::Normal&&MB->Kind==EICMonsterKind::Normal;
    Child.ColorSource=Shared?(Color.ColorSource.IsNone()?Color.Monster:Color.ColorSource):Body.Monster;
    Child.FaceSource=Shared?(Face.FaceSource.IsNone()?Face.Monster:Face.FaceSource):Body.Monster;
    FICMonsterRow RA=*MA,RB=*MB;BuildIndividual(A,RA);BuildIndividual(B,RB);
    const double Bonus=GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->GetMastery(TEXT("breed")).RareHatchBonus;
    Child.bRare=FMath::FRand()<FMath::Clamp(Rule.MutationChance+Bonus,0.,1.);
    const auto Amount=[](const FICMonsterRow& Row,EICStat Stat){double V=0;for(const auto& M:Row.PetBuffs)if(M.Stat==Stat)V+=M.Flat;return V;};
    const auto Species=GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->PetSpecies();
    for(EICStat Stat:{EICStat::STR,EICStat::CON,EICStat::INT,EICStat::DEX,EICStat::LUK})
    {
        const bool FromA=Stat==EICStat::STR?&Color==&A:Stat==EICStat::CON?&Body==&A:Stat==EICStat::INT?&Face==&A:FMath::RandBool();
        double Value=Amount(FromA?RA:RB,Stat),Cap=0;
        for(const auto* Row:Species)Cap=FMath::Max(Cap,Amount(*Row,Stat)*1.2);
        if(Child.bRare)Value=FMath::FloorToDouble(Value*1.2);
        Value=FMath::Min(Value,FMath::FloorToDouble(Cap));
        if(Value>0){auto& M=Child.InheritedStats.AddDefaulted_GetRef();M.Stat=Stat;M.Flat=Value;}
    }
    return Child;
}''')
 s=section(s,'bool UICPetActivitySubsystem::StartBreeding(', 'bool UICPetActivitySubsystem::BreedReady(',r'''TArray<int32> UICPetActivitySubsystem::OwnedPets() const
{
    TArray<int32> IDs;GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState().Individuals.GetKeys(IDs);IDs.Sort();return IDs;
}

bool UICPetActivitySubsystem::Synthesize(int32 Species,FText& Reason)
{
    Reason=ICText::Get(TEXT("PetRosterUnavailable"));
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    auto* Codex=GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    if(Species<0||Species>=1000||!State->FlushParticipants())return false;
    const auto* Row=Codex->FindPet(Species);if(!Row||Row->bDeprecated)return false;
    auto W=State->ExportState();if(!W.bPlayerCreated)return false;
    if(W.Codex.Individuals.Num()>=OwnedLimit){Reason=ICText::Get(TEXT("PetRosterFull"));return false;}
    if(W.Codex.PetEssence.FindRef(Species)<100){Reason=ICText::Get(TEXT("PetRosterEssence"));return false;}
    if(W.Codex.NextIndividualID>=MAX_int32)return false;
    auto Pet=Parent(Species,W);Pet.Name=Codex->PetName(Species).ToString();Pet.Genes=FIntVector::ZeroValue;
    Pet.bAtlasPermanent=true;Pet.ColorSource=Pet.FaceSource=Pet.Monster;
    W.Codex.PetEssence.FindChecked(Species)-=100;
    W.Codex.Individuals.Add(W.Codex.NextIndividualID++,Pet);W.Codex.UnlockedPets.Add(Species);
    if(!State->CommitGameplayTransaction(W,FGuid::NewGuid()))return false;
    Reason=ICText::Get(TEXT("PetRosterCreated"));return true;
}

bool UICPetActivitySubsystem::ReleasePet(int32 Pet,FText& Reason)
{
    Reason=ICText::Get(TEXT("PetRosterBusy"));
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();if(!State->FlushParticipants())return false;
    auto W=State->ExportState();if(!W.Codex.Individuals.Contains(Pet))return false;
    if(W.Codex.Tracking.Pet==Pet||W.Codex.FarmPet==Pet)return false;
    for(const auto& J:W.Codex.Breeding)if(J.Value.ParentA==Pet||J.Value.ParentB==Pet)return false;
    for(auto It=W.Codex.CharacterPets.CreateIterator();It;++It)if(It.Value()==Pet)It.RemoveCurrent();
    for(auto It=W.Codex.FenceCarePets.CreateIterator();It;++It)if(It.Value()==Pet)It.RemoveCurrent();
    W.Codex.PetLastCareDay.Remove(Pet);W.Codex.Individuals.Remove(Pet);
    if(!State->CommitGameplayTransaction(W,FGuid::NewGuid()))return false;
    Reason=ICText::Get(TEXT("PetRosterReleased"));return true;
}

bool UICPetActivitySubsystem::StartBreeding(FGuid Fence,int32 ParentA,int32 ParentB)
{
    LastFailure=ICText::Get(TEXT("PetRosterParents"));
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if(ParentA==ParentB||!State->FlushParticipants())return false;
    auto W=State->ExportState();const auto Idle=IdlePets();
    if(!Idle.Contains(ParentA)||!Idle.Contains(ParentB))return false;
    const auto* Piece=W.PlayerHouse.Find(Fence);
    if(!Piece||Piece->Kind!=EICHousePiece::PetFence||W.Codex.Breeding.Contains(Fence))return false;
    const auto A=Parent(ParentA,W),B=Parent(ParentB,W);const auto* Rule=Rules(A.Region);if(!Rule)return false;
    auto Child=Generate(A,B,*Rule,A.Region);if(Child.Monster.IsNone())return false;
    Child.ParentA=ParentA;Child.ParentB=ParentB;
    auto& Job=W.Codex.Breeding.Add(Fence);Job.ParentA=ParentA;Job.ParentB=ParentB;
    Job.ReadyAtMinute=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute+Rule->BreedMinutes;
    Job.Pending=MoveTemp(Child);
    if(!State->CommitGameplayTransaction(W,FGuid::NewGuid()))return false;
    LastFailure=FText::GetEmpty();AnnouncedHatches.Remove(Fence);return true;
}

bool UICPetActivitySubsystem::StartAtlasBreeding(FGuid Fence,int32 Pet)
{
    // Compatibility entry point deliberately rejects the retired essence/crop workflow.
    LastFailure=ICText::Get(TEXT("PetRosterParents"));return false;
}''')
 s=section(s,'bool UICPetActivitySubsystem::ClaimHatch(', 'bool UICPetActivitySubsystem::CancelBreeding(',r'''bool UICPetActivitySubsystem::ClaimHatch(FGuid Fence,const FString& Name)
{
    LastFailure=ICText::Get(TEXT("PetRosterName"));const FString Safe=Name.TrimStartAndEnd();
    if(Safe.IsEmpty()||Safe.Len()>24||Safe.Contains(TEXT("\n"))||Safe.Contains(TEXT("\r")))return false;
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();if(!State->FlushParticipants())return false;
    auto W=State->ExportState();const auto* Job=W.Codex.Breeding.Find(Fence);
    LastFailure=ICText::Get(TEXT("PetRosterNotReady"));
    if(!Job||!BreedReady(*Job)||W.Codex.NextIndividualID>=MAX_int32)return false;
    if(W.Codex.Individuals.Num()>=OwnedLimit){LastFailure=ICText::Get(TEXT("PetRosterFull"));return false;}
    auto Child=Job->Pending;Child.Name=Safe;Child.bAtlasPermanent=true;Child.ExpiresAtMinute=0;
    const bool Cross=Job->ParentA>=1000&&Job->ParentB>=1000&&Parent(Job->ParentA,W).Region!=Parent(Job->ParentB,W).Region;
    W.Codex.Individuals.Add(W.Codex.NextIndividualID++,Child);W.Codex.Breeding.Remove(Fence);
    GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->Award(W,TEXT("breed"),40);
    const FGuid Tx=FGuid::NewGuid();auto E=UICAtlasAchievementLibrary::Make(Tx,TEXT("egg_hatched"),Child.Monster,Child.Region,1,0,GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute);
    E.Values.Add(TEXT("variant"),Child.bRare?TEXT("rare"):TEXT("normal"));E.Values.Add(TEXT("crossRegion"),Cross?TEXT("true"):TEXT("false"));
    E.Values.Add(TEXT("generation"),Child.bGenetic?TEXT("genetic"):TEXT("legacy"));UICAtlasAchievementLibrary::Record(W,E);
    if(!State->CommitGameplayTransaction(W,Tx))return false;
    AnnouncedHatches.Remove(Fence);LastFailure=FText::GetEmpty();return true;
}''')
 s=s.replace('if(Individual.bAtlasPermanent)','''if(Individual.bGenetic)
    {
        Out.PetBuffs=Individual.InheritedStats;Out.PetBuffDescription=FText::GetEmpty();
        auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
        if(Out.Kind==EICMonsterKind::Normal)
        {
            if(const auto* Color=D->Find<FICMonsterRow>(Individual.ColorSource,R);Color&&Color->MaterialOverrides.Num()>0)
            {if(Out.MaterialOverrides.Num()<2)Out.MaterialOverrides.SetNum(2);Out.MaterialOverrides[0]=Color->MaterialOverrides[0];}
            if(const auto* Face=D->Find<FICMonsterRow>(Individual.FaceSource,R);Face&&Face->MaterialOverrides.Num()>1)
            {if(Out.MaterialOverrides.Num()<2)Out.MaterialOverrides.SetNum(2);Out.MaterialOverrides[1]=Face->MaterialOverrides[1];}
        }
        return;
    }
    if(Individual.bAtlasPermanent)''')
 s=s.replace('    const auto* ColorGene = Gene(Pet.Genes.Y);','    if(Pet.bGenetic)return;\n    const auto* ColorGene = Gene(Pet.Genes.Y);')
 return s
edit(base+'Private/Codex/ICPetActivitySubsystem.cpp',activity)

def reward(s):
 start=s.index('        const FICMonsterRow* Pet=nullptr;bool Rare=false;')
 end=s.index('\n    }',start)
 return s[:start]+'''        if(const auto* I=World.Codex.Individuals.Find(*Index))
        {
            if(I->bGenetic)Mods.Append(I->InheritedStats);
            else if(const auto* Pet=D->Find<FICMonsterRow>(I->Monster,R))
                for(auto M:Pet->PetBuffs){if(I->bRare)M.Flat=FMath::FloorToDouble(M.Flat*1.2);Mods.Add(M);}
        }'''+s[end:]
edit(base+'Private/Inventory/Rewards/ICRewardService.cpp',reward)
