"""Small caches use actual active resource yields, never housing decorations."""
import re


def small_cache_materials(region, resources, items):
    result = []
    for activity in ('Woodcutting', 'Mining', 'Gathering'):
        candidates = sorted({item
            for resource in resources
            if resource['RegionID'] == region and resource['Activity'] == activity
            and resource.get('bDeprecated') != 'True' and resource.get('bTestOnly') != 'True'
            for item in re.findall(r'ItemID="([^"]+)"', resource['Yields'])
            if item in items and items[item].get('bDeprecated') != 'True'
            and items[item].get('bTestOnly') != 'True'})
        if not candidates:
            raise ValueError(f'{region}: no active {activity} reward')
        result.append(candidates[(int(region[1:]) - 1) % len(candidates)])
    return result
