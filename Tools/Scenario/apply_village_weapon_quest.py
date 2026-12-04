"""Publish the R01 integration of the campaign's first weapon crafting milestone."""

from apply_leon_companion_quests import (
    DEFINITION_STRINGS, DIALOGUE, DIALOGUE_STRINGS, QUESTS, QUEST_STRINGS, REGISTRY, REWARDS,
    asset_path, merge_rows, meta, name_list, table_rows,
)


QUEST_ID = "QST_CAMPAIGN_M09"
NPC = "NPC_R01_008"
ANCHOR = "ANC_R01_008_HOME"
FORGE = "ANC_FORGE_001"
PREREQUISITE = "QST_SCN_R01_001"
REWARD = "RWD_CAMPAIGN_M09"


def generate():
    assert PREREQUISITE in {row["ID"] for row in table_rows(QUESTS)}
    actor = next(row for row in table_rows("NPC/DT_IC_NPC") if row["ID"] == NPC)
    assert actor["InitialAnchorID"] == ANCHOR
    anchors = {row["ID"]: row for row in table_rows("World/DT_IC_Anchor")}
    assert anchors[ANCHOR]["OwnerNPCID"] == NPC and FORGE in anchors

    recipes = [
        ("SWORD", "검"), ("BOW", "활"), ("STAFF", "마법스태프"), ("WAND", "치유완드"),
    ]
    known_recipes = {row["ID"]: row for row in table_rows("Recipes/DT_IC_Recipe")}
    dialogues, dialogue_text, objectives, quest_text = [], [], [], [
        {"Key": "Campaign.M09.Title", "SourceString": "첫 무기는 새로"},
        {"Key": "Campaign.M09.Description", "SourceString": "레온의 부탁으로 시골마을 용비늘을 모아 제작대에서 2단계 무기 네 가지 중 하나를 만든다."},
    ]
    for family, name in recipes:
        recipe = f"RCP_WPN_{family}_002"
        assert known_recipes[recipe]["bUnlockedByDefault"] == "True"
        key = f"Campaign.M09.{family}"
        quest_text.append({"Key": key, "SourceString": f"제작대에서 시골 마을 {name} 제작 완료"})
        objectives.append(
            f'(ObjectiveID="OBJ_CAMPAIGN_M09_{family}",DescriptionKey="{key}",Type="Craft",'
            f'Target=(Type="Recipe",ID="{recipe}"),OutputItemID="EQP_WPN_{family}_002",'
            f'RequiredCount=1,RequiredValue=1,Compare="GreaterOrEqual",DialogueID="None",GuidanceAnchorID="{FORGE}")'
        )

    lines = {
        "OFFER": "멀리 나가려면 손에 맞는 새 무기가 있어야지. 드래곤을 잡아서 시골마을 용비늘을 모아 봐. 제작대에서 2단계 검, 활, 마법스태프, 치유완드 중 하나를 만들 수 있어.",
        "ACTIVE": "제작대의 레시피 상세를 열면 쓰고 있는 무기랑 비교할 수 있어. 네가 주로 쓸 걸 하나만 고르면 돼.",
        "READY": "만들었구나. 이제 어느 계열이 손에 맞는지 네가 직접 알겠지?",
        "DONE": "새 무기는 네가 가져가. 다음 지역에서 필요한 재료를 보면, 이번처럼 직접 고르면 돼.",
    }
    for phase, line in lines.items():
        dialogue_id, key = f"DLG_CAMPAIGN_M09_{phase}", f"Campaign.M09.{phase}"
        dialogue_text.append({"Key": key, "SourceString": line, "Comment": "시골 마을 무기 제작 의뢰"})
        dialogues.append({
            **meta(dialogue_id), "NPCID": NPC, "EntryNodeID": "N001",
            "Availability": '(Policy="All",Conditions=())', "SelectionPriority": "0",
            "Nodes": (f'((NodeID="N001",SpeakerNPCID="{NPC}",TextKey="{key}",NextNodeID="None",'
                      'Choices=(),GestureMontage="None",Expression="Neutral",ExpressionStrength=0.5))'),
        })

    quest = {
        **meta(QUEST_ID, "Campaign.M09.Title", "Campaign.M09.Description"),
        "QuestType": "Main", "bTutorial": "False", "IsAutoAccept": "False", "bListBeforeAccept": "False",
        "RegionID": "R01", "ChainID": "None", "PrerequisiteQuestIDs": name_list([PREREQUISITE]),
        "AcceptanceConditions": "()", "OfferNPCID": NPC, "OfferAnchorID": ANCHOR,
        "AcceptanceQuestItems": "()", "ObjectiveGroupPolicy": "All",
        "ObjectiveGroups": '((Policy="Any",Objectives=(' + ",".join(objectives) + ')))',
        "CompletionMode": "NPCInteraction", "TurnInNPCID": NPC, "TurnInAnchorID": ANCHOR,
        "RewardID": REWARD, "SuccessorQuestIDs": "()", "bEndingQuest": "False", "bAllowAbandon": "True",
        "bRepeatable": "False", "Icon": "None",
        **{f"{phase.title()}DialogueID": f"DLG_CAMPAIGN_M09_{phase}" for phase in ("OFFER", "ACTIVE", "READY")},
        "CompletedDialogueID": "DLG_CAMPAIGN_M09_DONE",
    }
    reward = {**meta(REWARD), "Items": "()", "Gold": "60", "Affinity": "()", "UnlockRecipeIDs": "()", "Overflow": "RejectAll"}
    registry = [
        {**meta(row["ID"]), "DefinitionType": kind, "RegionID": "R01", "ReplacementID": "None",
         "DefinitionTable": asset_path(table), "Notes": "Campaign weapon crafting milestone"}
        for table, kind, rows in ((QUESTS, "Quest", [quest]), (DIALOGUE, "Dialogue", dialogues), (REWARDS, "Reward", [reward]))
        for row in rows
    ]
    outputs = {
        QUESTS: [quest], DIALOGUE: dialogues, REWARDS: [reward], REGISTRY: registry,
        QUEST_STRINGS: quest_text, DIALOGUE_STRINGS: dialogue_text,
    }
    for relative, rows in outputs.items():
        merge_rows(relative, rows)
    return outputs


if __name__ == "__main__":
    generate()
