"""Derive workstation region filters from the project's active acquisition and recipe tables."""

import csv
import re
from collections import Counter, defaultdict
from functools import cache
from pathlib import Path


DATA = Path(__file__).resolve().parents[2] / 'Data'
REGION = re.compile(r'(?:^|_)R(0[1-9]|1[0-7])(?:_|$)')
ITEM_ID = re.compile(r'\bItemID="?([A-Z][A-Z0-9_]*)')


def read(relative):
    with (DATA / relative).open(encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        return list(reader.fieldnames), list(reader)


def active(row):
    return row.get('bDeprecated') != 'True' and row.get('bTestOnly') != 'True'


def item_ids(row, field):
    return ITEM_ID.findall(row[field])


def region_key(number):
    return f'R{number:02d}'


def main():
    recipe_path = 'Recipes/DT_IC_Recipe.csv'
    fields, rows = read(recipe_path)
    sources = defaultdict(set)
    for table, columns, plain in (
        ('DT_IC_Resource', ('Yields', 'RareYield'), ()),
        ('DT_IC_Crop', ('HarvestYields',), ('SeedItemID',)),
        ('DT_IC_Fish', (), ('ItemID',)),
        ('DT_Ranching', ('Products', 'WeightedProducts'), ()),
        ('DT_IC_FishingPoint', ('RegionalItems',), ()),
    ):
        for row in read(f'Life/{table}.csv')[1]:
            match = REGION.fullmatch(row['RegionID'])
            if not match or not active(row):
                continue
            items = [row[field] for field in plain]
            for field in columns:
                items.extend(item_ids(row, field))
            for item in items:
                if item and item != 'None':
                    sources[item].add(int(match[1]))

    recipes = {row['ID']: row for row in rows if active(row)}
    items = {row['ID']: row for row in read('Items/DT_IC_Item.csv')[1] if active(row)}
    producers = defaultdict(list)
    for recipe_id, row in recipes.items():
        for item in item_ids(row, 'Results'):
            producers[item].append(recipe_id)

    unknown_origins = Counter()

    @cache
    def item_region(item, previous):
        if item not in items:
            raise ValueError(f'Invalid active recipe item: {item}')
        if item in sources:
            return min(sources[item])
        alternatives = [recipe_region(recipe, previous) for recipe in producers[item] if recipe not in previous]
        if alternatives:
            return min(alternatives)
        match = REGION.search(item)
        if match:
            return int(match[1])
        unknown_origins[item] += 1
        return 1

    @cache
    def recipe_region(recipe, previous=()):
        row = recipes[recipe]
        chain = (*previous, recipe)
        tier_region = {1: 1, 2: 9, 3: 14}.get(int(row['StationTier'] or 1), 1)
        required = item_ids(row, 'Ingredients') + item_ids(row, 'Tools')
        discovered = row['RequiredDiscoveredItem']
        if discovered and discovered != 'None':
            required.append(discovered)
        ranks = [tier_region, *(item_region(item, chain) for item in required)]
        for choices in re.findall(r'ItemIDs=\(([^()]*)\)', row['IngredientGroups']):
            candidates = [value.strip(' "') for value in choices.split(',') if value.strip(' "')]
            if candidates:
                ranks.append(min(item_region(item, chain) for item in candidates))
        return max(ranks)

    if 'DisplayRegionID' not in fields:
        fields.append('DisplayRegionID')
    for row in rows:
        row['DisplayRegionID'] = region_key(recipe_region(row['ID'])) if active(row) else ''
    with (DATA / recipe_path).open('w', encoding='utf-8', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    print('Active recipe regions:', sorted(Counter(row['DisplayRegionID'] for row in rows if active(row)).items()))
    if unknown_origins:
        print('Common ingredients without region-bearing source rows:', sorted(unknown_origins))


if __name__ == '__main__':
    main()
