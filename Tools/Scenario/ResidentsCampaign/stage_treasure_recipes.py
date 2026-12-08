"""Author fixed, unplaced treasure contents and recipe acquisition. No world mutations."""
import csv, collections, copy, re, shutil
from common import *
from treasure_reward_rules import small_cache_materials

OUT=WORK/'TreasureRecipes'
TEXT=[]
def add(table,key,ko,en,ja):
    TEXT.append((table,key,ko,en,ja));return key
def save(rel,rows):
    backup=OUT/'Before'/rel
    if not backup.exists():
        backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(ROOT/rel,backup)
    write_csv(rel,rows)
def amounts(values):return '('+','.join(f'(ItemID="{k}",Count={v})' for k,v in values)+')'
def names(values):return '('+','.join('"'+x+'"' for x in values)+')'
def ids(value):return re.findall(r'ItemID="([^"]+)"',value)
def active(row):return row.get('bDeprecated','False')!='True' and row.get('bTestOnly','False')!='True'
def main():
    OUT.mkdir(parents=True,exist_ok=True)
    styles=csv_rows('Data/Life/DT_IC_HouseStyle.csv')
    retired={r['Name'] for r in styles if r['Kind'] in ['Beam','Railing']}
    for r in styles:r['bRetiredFromConstruction']='True' if r['Name'] in retired else 'False'
    save('Data/Life/DT_IC_HouseStyle.csv',styles)
    allrecipes=csv_rows('Data/Recipes/DT_IC_Recipe.csv')
    for r in allrecipes:
        if r['HousingVariant'] in retired:r['bDeprecated']='True'
        elif r['HousingVariant']=='STARTER_CornerPost':r['bDeprecated']='False'
    recipes={r['ID']:r for r in allrecipes if active(r)}
    items={r['ID']:r for r in csv_rows('Data/Items/DT_IC_Item.csv') if active(r)}
    definitions={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
    producers=collections.defaultdict(list)
    for rid,r in recipes.items():
        for item in ids(r['Results']):producers[item].append(rid)
    memo={}
    def region_item(item,seen):
        # Raw resources carry their actual source region in the ID. Processed products
        # inherit the latest required region through their complete ingredient graph.
        if item in producers:
            candidates=[region_recipe(rid,seen) for rid in producers[item] if rid not in seen]
            if candidates:return min(candidates)
        return max([int(x) for x in re.findall(r'(?:^|_)R(\d{2})(?:_|$)',item)] or [1])
    def region_recipe(rid,seen=frozenset()):
        if rid in memo:return memo[rid]
        if rid in seen:raise ValueError('Recipe ingredient cycle '+rid)
        r=recipes[rid];n=max([region_item(x,seen|{rid}) for x in ids(r['Ingredients'])] or [1])
        assert 1<=n<=17,(rid,n)
        memo[rid]=n;return n
    regions={rid:region_recipe(rid) for rid in recipes}
    # Retain IDs 001..020 in every region so already opened legacy IDs remain opened.
    # New recipe rewards on already-opened IDs are reconciled once by the runtime.
    chests=[];rewards=[];manifest=[];sources={};bundles=collections.defaultdict(list)
    for rid,r in recipes.items():
        variant=r.get('HousingVariant','')
        if variant and variant!='None' and r['StationType']=='BUILD':
            match=re.search(r'(House\d+[^_]+)',variant)
            family=match.group(1) if match else variant.split('_')[0]+'_'+variant.split('_')[1] if '_' in variant else variant
            key='BUILD_'+family
        else:key=r.get('StationType','')
        bundles[(regions[rid],key)].append(rid)
    for n in range(1,18):
        region=f'R{n:02}';bins=[[] for _ in range(10)]
        # Keep architectural families together; spread individual food/weapon recipes.
        groups=[(key,sorted(v)) for (rn,key),v in bundles.items() if rn==n]
        for key,group in sorted(groups,key=lambda x:(not x[0].startswith('BUILD_'),-len(x[1]),x[0])):
            chunks=[group] if key.startswith('BUILD_') else [[x] for x in group]
            for chunk in chunks: min(bins,key=len).extend(chunk)
        # Some regions have fewer than ten families; split only when necessary.
        for bucket in bins:
            if not bucket:
                donor=max(bins,key=len)
                assert len(donor)>1,(region,'fewer than ten recipes')
                bucket.append(donor.pop())
        material_pool=small_cache_materials(region,csv_rows('Data/Life/DT_IC_Resource.csv'),items)
        for i in range(1,21):
            ident=f'CH_{region}_{i:03}';reward='RWD_'+ident;kind='B' if i<=10 else 'A' if i<=15 else 'D'
            unlock=bins[i-1] if i<=10 else []
            if i<=10: loot=[]
            elif i<=15:
                offset=i-11
                loot=[(material_pool[offset%len(material_pool)],2 if i==12 else 1)] if i<=13 else []
            else:
                stat=['STR','DEX','INT','CON','LUK'][i-16]
                strength=1 if n<=6 else 3 if n<=12 else 5
                loot=[(f'ITM_GROWTH_{stat}_{strength:02}',2)]
            for item,count in loot:assert item in items and count>0,item
            gold=(30*n*n) if kind=='A' and i>=14 else 0
            chests.append({'---':ident,'RegionID':region,'Type':kind,'RewardID':reward,'DisplayOrder':str(i),'Hint':''})
            key=reward+'.NAME';ko=f'{region} '+{'A':'아이템','B':'레시피','D':'성장의 서'}[kind]+f' 상자 {i:02}'
            add('ST_IC_Definitions',key,ko,f'{region} '+{'A':'Item','B':'Recipe','D':'Growth book'}[kind]+f' chest {i:02}',f'{region} '+{'A':'アイテム','B':'レシピ','D':'成長の書'}[kind]+f'の宝箱 {i:02}')
            rewards.append({'---':reward,'ID':reward,'Items':amounts(loot),'Gold':str(gold),'Affinity':'()',
                'UnlockRecipeIDs':names(unlock),'Overflow':'RejectAll','NameKey':key,'DescriptionKey':'',
                'Tags':'(GameplayTags=)','DataVersion':'4','bDeprecated':'False','bTestOnly':'False'})
            for rid in unlock:assert rid not in sources; sources[rid]=ident
            manifest.append(dict(id=ident,region=region,type={'A':'items','B':'recipes','D':'growth'}[kind],name=ko,
                recipes=[dict(id=rid,name=definitions.get(recipes[rid]['NameKey'],rid),station=recipes[rid]['StationType']) for rid in unlock],
                items=[dict(id=item,name=definitions.get(items[item]['NameKey'],item),count=count) for item,count in loot],gold=gold,
                bp='/Game/IsekaiClass/World/Blueprints/Treasure/BP_IC_Treasure_'+{'A':'Items','B':'Recipe','D':'Growth'}[kind]))
    assert set(sources)==set(recipes)
    for r in allrecipes:
        r['bRequiresRecipeDiscovery']='True' if r['ID'] in recipes else 'False'
        if r['ID'] in recipes:r['bUnlockedByDefault']='False'
    questrows=csv_rows('Data/Quest/DT_IC_Quest.csv');qbyreward={q['RewardID']:q for q in questrows}
    questrewards=csv_rows('Data/Rewards/DT_IC_Reward.csv');used=set();quest_sources=[]
    for reward in questrewards:
        if reward['UnlockRecipeIDs'] in ['','()']:continue
        quest=qbyreward.get(reward['ID']);assert quest,reward['ID']
        rn=int(quest['RegionID'][1:]);existing=re.findall(r'"([^"]+)"',reward['UnlockRecipeIDs'])
        candidates=[rid for rid in existing if rid in recipes and regions[rid]<=rn and rid not in used]
        if not candidates:
            candidates=sorted(rid for rid in recipes if regions[rid]<=rn and rid not in used and recipes[rid]['StationType'] in ['COOK','SMOKE','DRY','FERMENT'])
        assert candidates
        rid=candidates[0];used.add(rid);reward['UnlockRecipeIDs']=names([rid]);quest_sources.append(dict(quest=quest['ID'],recipe=rid,region=quest['RegionID']))
    for table in ['World/DT_IC_TreasureChest','Rewards/DT_IC_TreasureReward','Recipes/DT_IC_Recipe','Rewards/DT_IC_Reward']:
        save('Data/'+table+'.csv',{'World/DT_IC_TreasureChest':chests,'Rewards/DT_IC_TreasureReward':rewards,'Recipes/DT_IC_Recipe':allrecipes,'Rewards/DT_IC_Reward':questrewards}[table])
    strings={
        'TreasureOpen':('보물상자 열기','Open treasure chest','宝箱を開ける'),
        'TreasureInvalid':('상자 ID와 보상 데이터를 확인하세요.','Check the chest ID and reward data.','宝箱IDと報酬データを確認してください。'),
        'TreasureBagFull':('가방 공간이 부족합니다. 상자는 열리지 않았습니다.','Not enough bag space. The chest remains unopened.','バッグの空きが足りません。宝箱は開いていません。'),
        'TreasureLearned':('새 레시피를 습득했습니다. 제작대와 도감에서 확인하세요.','New recipes learned. Check your workstations and codex.','新しいレシピを習得しました。作業台と図鑑で確認できます。'),
        'TreasureKnown':('이미 배운 레시피입니다. 상자를 도감에 기록했습니다.','Recipes already learned. The chest was recorded in the codex.','習得済みのレシピです。宝箱を図鑑に記録しました。'),
        'TreasureCollected':('보물을 획득하고 도감에 기록했습니다.','Treasure collected and recorded in the codex.','宝物を獲得し、図鑑に記録しました。'),
        'TreasureItems':('아이템 상자','Item chest','アイテムの宝箱'),
        'TreasureRecipes':('레시피 상자','Recipe chest','レシピの宝箱'),
        'TreasureGrowth':('성장의 서 상자','Growth book chest','成長の書の宝箱'),
        'TreasureFound':('발견 완료','Collected','発見済み'),
        'TreasureUnopened':('미발견','Unopened','未発見'),
        'TreasureCodexEntry':('{0} · {1} · {2}','{0} · {1} · {2}','{0} · {1} · {2}'),
        'TreasureCodexTotals':('레시피 {0}/{1} · 아이템 {2}/{3} · 성장의 서 {4}/{5}','Recipes {0}/{1} · Items {2}/{3} · Growth books {4}/{5}','レシピ {0}/{1} · アイテム {2}/{3} · 成長の書 {4}/{5}'),
        'TreasureRecipeSource':('아직 배우지 않은 레시피입니다.\n{0}의 레시피 상자를 찾아보세요. 일부 퀘스트 보상으로도 배울 수 있습니다.','Recipe not learned yet.\nExplore {0} for recipe chests. Some quests also teach recipes.','未習得のレシピです。\n{0}のレシピの宝箱を探しましょう。一部のクエスト報酬でも習得できます。'),
        'TreasureRecipeLocked':('레시피 상자 또는 퀘스트 보상으로 습득할 수 있습니다.','Learn from a recipe chest or quest reward.','レシピの宝箱やクエスト報酬で習得できます。')}
    for key,values in strings.items():add('ST_IC_UI',key,*values)
    for table in set(x[0] for x in TEXT):
        rel='Data/StringTables/'+table+'.csv';rows={r['Key']:r for r in csv_rows(rel)}
        for tab,key,ko,en,ja in TEXT:
            if tab==table:rows[key]={'Key':key,'SourceString':ko}
        save(rel,list(rows.values()))
    for lang,index in [('English',3),('Japanese',4)]:
        with (ROOT/'Data/Localization'/f'{lang}_TreasureRecipes.tsv').open('w',encoding='utf-8',newline='') as f:
            csv.writer(f,delimiter='\t').writerows((x[2].replace('\n',r'\n'),x[index].replace('\n',r'\n')) for x in TEXT)
    result=dict(chests=manifest,recipe_sources=sources,quest_sources=quest_sources,recipe_regions=regions,
        counts=dict(chests=len(chests),recipes=len(recipes),quest_rewards=len(quest_sources)),retired_variants=sorted(retired),placed=False)
    write_json(OUT/'Manifest.json',result)
    print(json.dumps(dict(counts=result['counts'],regional_recipe_counts=collections.Counter(regions.values())),ensure_ascii=False))

if __name__=='__main__':main()
