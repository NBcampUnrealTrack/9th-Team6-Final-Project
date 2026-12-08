// Read the same data files and filters as the current AtlasRebuild life pages.
// Output JSON to stdout; no atlas or project data are modified.
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const atlas = process.argv[2] || String.raw`K:\CLASS\AtlasStorage_20261205\Docs\AtlasRebuild`;
global.window = global;
for (const file of [
  'project-data.js', 'design.js', 'life-regional-plan.js', 'skill-catalog.js',
  'boss-design.js', 'boss-showcase-plan.js', 'boss-looks.js',
  '../Scenario/ProductionAtlas/dist/weapon-variants.js', 'weapon-equipment.js',
  'workshop-redesign.js', 'cook-expansion.js', 'cook-banquets.js',
  'cook-regional-processing.js', 'cook-regions.js', 'atlas-ranch-rules.js',
  'weapon-region-rebalance.js', 'stat-config.js', 'atlas-rules.js', 'atlas-game-values.js'
]) vm.runInThisContext(fs.readFileSync(path.resolve(atlas, file), 'utf8'), {filename: file});

const D = global.PROJECT_DATA, L = global.ATLAS_GAME_VALUES, W = global.ATLAS_WORKSHOP_REDESIGN;
const result = {scope: {}, missingRecipe: [], waterErrors: []};
function add(tab, id, source, region, role, name) {
  if (!id || id === 'None') return;
  (result.scope[tab] ??= []).push({id, source, region: region || '', role, name: name || ''});
}
for (const r of D.regions) {
  for (const x of r.resources) if (['gather', 'mine', 'wood'].includes(x.kind) && x.item?.id)
    add(x.kind, x.item.id, x.id, r.id, 'output', x.item.name);
  for (const c of r.crops) if (L.crops[c.id]) {
    for (const grade of c.grades || []) {
      add('farm', grade.seed?.id, c.id, r.id, 'seed', grade.seed?.name);
      add('farm', grade.crop?.id, c.id, r.id, 'crop', grade.crop?.name);
    }
  }
  for (const f of r.fish)
    add('fish', f.item?.id, f.id, r.id, 'fish', f.item?.name);
  for (const water of r.waters || []) {
    try {
      const plan = global.ATLAS_DESIGN.waterPlan(r, water);
      for (const treasure of plan.treasures || [])
        add('fish', treasure.item?.id, water.id, r.id, 'water-item', treasure.item?.name);
    } catch (error) { result.waterErrors.push({water: water.id, error: error.message}); }
  }
}
for (const tab of ['cook', 'craft']) for (const rec of W[tab]) {
  const saved = L.recipe[rec.id];
  // Cook deliberately hides recipes lacking current values; craft renders them.
  if (!saved) {
    result.missingRecipe.push({tab, id: rec.id, name: rec.name, shown: tab === 'craft'});
    if (tab === 'cook') continue;
  }
  const out = saved?.result?.ItemID || rec.outputItemId;
  add(tab, out, rec.id, saved?.region || rec.reachRegion, 'output', saved?.result?.title || rec.name);
  for (const p of saved?.ingredients || rec.parts || [])
    add(tab, p.ItemID || p.id, rec.id, saved?.region || rec.reachRegion, 'ingredient', p.title || p.name);
}
// Station material lists are shown on these same pages. The building station
// itself is excluded as requested.
for (const station of W.stations) {
  if (station.name === '건축대') continue;
  const tab = ['훈제 조리대', '발효통', '건조대'].includes(station.name) ? 'cook' : 'craft';
  for (const tier of station.tiers || []) for (const p of tier.materials || [])
    add(tab, p.id, `${station.name} ${tier.level}단계`, p.region, 'ingredient', p.name);
}
for (const w of W.weapons) {
  add('weapons', w.item, w.id, w.unlockRegion, 'weapon', w.name);
  for (const p of w.parts || []) add('weapons', p.id, w.id, w.unlockRegion, 'ingredient', p.name);
}
for (const animal of global.ATLAS_RANCH_RULES.rows)
  for (const item of animal.outputs || []) add('ranch', item.id, animal.id, animal.region, 'output', item.name);

process.stdout.write(JSON.stringify(result));
