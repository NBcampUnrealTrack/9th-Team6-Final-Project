"""Generate the R01 companion quests and import them when run in Unreal Editor Python."""

import csv
import io
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "Data"
TABLE_ROOT = "/Game/IsekaiClass/Data/DataTable/"
QUESTS = "Quest/DT_IC_Quest"
DIALOGUE = "NPC/DT_IC_Dialogue"
REWARDS = "Rewards/DT_IC_Reward"
REGISTRY = "Registry/DT_IC_IDRegistry"
QUEST_STRINGS = "StringTables/ST_IC_Quest"
DIALOGUE_STRINGS = "StringTables/ST_IC_Dialogue"
DEFINITION_STRINGS = "StringTables/ST_IC_Definitions"


def csv_path(relative):
    return DATA / f"{relative}.csv"


def table_rows(relative):
    with csv_path(relative).open(encoding="utf-8-sig", newline="") as source:
        return list(csv.DictReader(source))


def merge_rows(relative, rows):
    path = csv_path(relative)
    raw = path.read_bytes()
    bom = raw.startswith(b"\xef\xbb\xbf")
    source = raw.decode("utf-8-sig")
    delimiter = "\r\n" if "\r\n" in source else "\n"
    fields = next(csv.reader(io.StringIO(source)))
    unknown = {key for row in rows for key in row} - set(fields)
    if unknown:
        raise ValueError(f"{relative}: missing columns {unknown}")
    key = fields[0]
    updates = {row[key]: row for row in rows}
    # Retain the original quoting and commas in unrelated Unreal rows.
    reader = csv.reader(io.StringIO(source))
    next(reader)
    lines = source.splitlines(keepends=True)
    chunks = lines[: reader.line_num]
    previous = reader.line_num
    for row in reader:
        record = lines[previous : reader.line_num]
        previous = reader.line_num
        if row and row[0] in updates:
            encoded = io.StringIO()
            csv.DictWriter(encoded, fields, lineterminator=delimiter).writerow(updates.pop(row[0]))
            chunks.append(encoded.getvalue())
        else:
            chunks.extend(record)
    if updates:
        if chunks and not chunks[-1].endswith(("\r", "\n")):
            chunks.append(delimiter)
        encoded = io.StringIO()
        csv.DictWriter(encoded, fields, lineterminator=delimiter).writerows(updates.values())
        chunks.append(encoded.getvalue())
    updated = "".join(chunks).encode("utf-8-sig" if bom else "utf-8")
    if updated != raw:
        path.write_bytes(updated)


def meta(row_id, name_key="", description_key=""):
    return {
        "---": row_id, "ID": row_id, "NameKey": name_key, "DescriptionKey": description_key,
        "Tags": "(GameplayTags=)", "DataVersion": "1", "bDeprecated": "False", "bTestOnly": "False",
    }


def asset_path(relative):
    return TABLE_ROOT + relative + "." + relative.rsplit("/", 1)[1]


def name_list(values):
    return "(" + ",".join(f'"{value}"' for value in values) + ")"


def add_content():
    story = json.loads((DATA / "Scenario/LeonCompanionQuests.json").read_text(encoding="utf-8"))
    leon = story["leon"]
    npc_rows = {row["ID"]: row for row in table_rows("NPC/DT_IC_NPC")}
    anchors = {row["ID"]: row for row in table_rows("World/DT_IC_Anchor")}
    available = {
        "Talk": {leon["npc"]},
        "Craft": {row["ID"] for row in table_rows("Recipes/DT_IC_Recipe")},
        "DeliverItem": {row["ID"] for row in table_rows("Items/DT_IC_Item")},
        "Defeat": {row["ID"] for row in table_rows("Combat/DT_IC_Monster")},
    }
    for person in [leon, *story["routes"]]:
        npc = npc_rows[person["npc"]]
        assert npc["InitialAnchorID"] == person["anchor"]
        assert anchors[person["anchor"]]["OwnerNPCID"] == person["npc"]
        assert npc["bClassmate"] == "False"

    quests, dialogue, rewards, registry, quest_text, dialogue_text = [], [], [], [], [], []
    definition_text = [
        {"Key": npc_rows[person["npc"]]["NameKey"], "SourceString": person["name"]}
        for person in [leon, *story["routes"]]
    ]

    def register(kind, table, row_id):
        registry.append({
            **meta(row_id), "DefinitionType": kind, "RegionID": "R01", "ReplacementID": "None",
            "DefinitionTable": asset_path(table), "Notes": "R01 Leon companion quests",
        })

    def add_dialogue(stem, phase, speaker, text):
        dialogue_id = f"DLG_{stem}_{phase}"
        key = f"{stem}.{phase}"
        dialogue_text.append({"Key": key, "SourceString": text, "Comment": "레온과 네 동료의 연속 의뢰"})
        dialogue.append({
            **meta(dialogue_id), "NPCID": speaker, "EntryNodeID": "N001",
            "Availability": '(Policy="All",Conditions=())', "SelectionPriority": "0",
            "Nodes": ('((NodeID="N001",SpeakerNPCID="' + speaker + '",TextKey="' + key
                      + '",NextNodeID="None",Choices=(),GestureMontage="None",'
                      'Expression="Neutral",ExpressionStrength=0.5))'),
        })
        register("Dialogue", DIALOGUE, dialogue_id)
        return dialogue_id

    def add_quest(stem, giver, stage, prerequisites, gold):
        quest_id = f"QST_{stem}"
        reward_id = f"RWD_{stem}"
        quest_type = stage["type"]
        target = leon["npc"] if quest_type == "Talk" else stage["target"]
        assert target in available[quest_type], target
        guide = leon["anchor"] if quest_type == "Talk" else stage.get("guide", "None")
        assert guide == "None" or guide in anchors
        target_kind = {"Talk": "NPC", "Craft": "Recipe", "DeliverItem": "Item", "Defeat": "Monster"}[quest_type]
        objective_dialogue = add_dialogue(stem, "OBJECTIVE", leon["npc"], stage["reply"]) if quest_type == "Talk" else "None"
        stage["id"] = quest_id
        stage["prerequisites"] = prerequisites
        title, summary, objective = f"{stem}.Title", f"{stem}.Description", f"{stem}.Objective"
        quest_text.extend({"Key": key, "SourceString": value} for key, value in (
            (title, stage["title"]), (summary, stage["offer"]), (objective, stage["objective"]),
        ))
        speaker, anchor = giver["npc"], giver["anchor"]
        ready = add_dialogue(stem, "READY", speaker, "준비됐으면 내게 알려 줘. 이제 이 약속은 내가 직접 잡을게." if giver != leon else "다들 올 수 있다면 이제 내가 직접 얘기해 볼게.")
        quests.append({
            **meta(quest_id, title, summary),
            "QuestType": "General", "bTutorial": "False", "IsAutoAccept": "False",
            "bListBeforeAccept": "False", "RegionID": "R01", "ChainID": "None",
            "PrerequisiteQuestIDs": name_list(prerequisites), "AcceptanceConditions": "()",
            "OfferNPCID": speaker, "OfferAnchorID": anchor, "AcceptanceQuestItems": "()",
            "ObjectiveGroupPolicy": "All",
            "ObjectiveGroups": (
                f'((Policy="All",Objectives=((ObjectiveID="OBJ_{stem}",DescriptionKey="{objective}",'
                f'Type="{quest_type}",Target=(Type="{target_kind}",ID="{target}"),'
                f'OutputItemID="None",RequiredCount={stage.get("count", 1)},RequiredValue=1,'
                f'Compare="GreaterOrEqual",bUseEffectiveStats=False,bAllowCurrentState=False,'
                f'DialogueID="{objective_dialogue}",GuidanceAnchorID="{guide}"))))'
            ),
            "CompletionMode": "NPCInteraction", "TurnInNPCID": speaker, "TurnInAnchorID": anchor,
            "RewardID": reward_id, "SuccessorQuestIDs": "()", "bEndingQuest": "False",
            "bAllowAbandon": "True", "bRepeatable": "False", "Icon": "None",
            "OfferDialogueID": add_dialogue(stem, "OFFER", speaker, stage["offer"]),
            "ActiveDialogueID": add_dialogue(stem, "ACTIVE", speaker, stage["objective"] + " 부탁해."),
            "ReadyDialogueID": ready,
            "CompletedDialogueID": add_dialogue(stem, "DONE", speaker, stage["done"]),
        })
        rewards.append({
            **meta(reward_id), "Items": "()", "Gold": str(gold), "Affinity": "()",
            "UnlockRecipeIDs": "()", "Overflow": "RejectAll",
        })
        register("Quest", QUESTS, quest_id)
        register("Reward", REWARDS, reward_id)
        return quest_id

    assert story["startAfter"] in {row["ID"] for row in table_rows(QUESTS)}
    endpoints = []
    for route in story["routes"]:
        dependency = story["startAfter"]
        for number, stage in enumerate(route["quests"], 1):
            dependency = add_quest(f"LEON_{route['key']}_{number:02}", route, stage, [dependency], (30, 20, 35)[number - 1])
        endpoints.append(dependency)
    add_quest("LEON_FARM_FINALE", leon, story["finale"], endpoints, 60)

    outputs = {
        QUESTS: quests, DIALOGUE: dialogue, REWARDS: rewards, REGISTRY: registry,
        QUEST_STRINGS: quest_text, DIALOGUE_STRINGS: dialogue_text, DEFINITION_STRINGS: definition_text,
    }
    for relative, rows in outputs.items():
        merge_rows(relative, rows)
    atlas = ROOT / "Docs/Scenario/ProductionAtlas/dist/leon-companions.js"
    atlas.write_text("window.LEON_COMPANIONS = " + json.dumps(story, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
    return outputs


def import_into_editor(unreal, outputs, updated_fields=None):
    table_api = unreal.DataTableFunctionLibrary
    assets = {}
    for relative, expected in outputs.items():
        asset = unreal.load_asset(asset_path(relative))
        if not asset:
            raise RuntimeError(f"Missing asset: {relative}")
        assets[relative] = asset
        path = csv_path(relative)
        if relative.startswith("StringTables/"):
            imported = unreal.ICBlueprintMaintenanceLibrary.import_ui_strings(asset, str(path))
        else:
            exported = table_api.export_data_table_to_csv_string(asset)
            reader = csv.DictReader(io.StringIO(exported))
            live = {row[reader.fieldnames[0]]: row for row in reader}
            fields = reader.fieldnames
            if not set(fields[1:]).issubset(expected[0]):
                raise RuntimeError(f"Unexpected live columns: {relative}: {fields}")
            for row in expected:
                changes = (updated_fields or {}).get(relative)
                if changes is not None:
                    live[row["ID"]].update({field: row[field] for field in changes})
                else:
                    live[row["ID"]] = {fields[0]: row["ID"], **{field: row[field] for field in fields[1:]}}
            source = io.StringIO()
            writer = csv.DictWriter(source, fields)
            writer.writeheader()
            writer.writerows(live.values())
            imported = table_api.fill_data_table_from_csv_string(asset, source.getvalue())
            if imported:
                ids = set(map(str, table_api.get_data_table_row_names(asset)))
                imported = ids == set(live)
        if not imported:
            raise RuntimeError(f"Import failed: {relative}")
    for relative, asset in assets.items():
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError(f"Save failed: {relative}")


if __name__ == "__main__":
    outputs = add_content()
    try:
        import unreal
    except ModuleNotFoundError:
        print("Generated Leon companion quest data.")
    else:
        import_into_editor(unreal, outputs)
        print("Saved Leon companion quest assets.")
