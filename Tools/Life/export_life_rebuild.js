const fs = require('node:fs');
const path = require('node:path');

const root = path.resolve(__dirname, '../..');
const atlas = path.join(root, 'Docs/Scenario/ProductionAtlas/dist');
global.window = {};
const cropCatalogue = path.join(atlas, 'life-expansion-crops.js');
if (fs.existsSync(cropCatalogue)) require(cropCatalogue);
for (const name of ['asset-review-data', 'ore-photos', 'life-rebuild-regions', 'life-region-revision', 'life-expansion-recipes', 'life-rebuild']) {
  require(path.join(atlas, name + '.js'));
}

const data = window.ATLAS_LIFE_REBUILD;
const recipes = new Set();
const products = new Set();
for (const region of data.regions) {
  if (region.resources.length > 10 ||
      region.minerals.length !== 5 || region.foods.length !== 20 || region.crafts.length !== 20 || !region.fishing) {
    throw new Error('Invalid regional catalogue: ' + region.id);
  }
  for (const item of [...region.resources, ...region.minerals, ...region.growth.flatMap(crop => crop.stages)]) {
    const file = path.join(root, 'Content', item.source?.replace('/Game/', '') + '.uasset');
    if (!fs.existsSync(file)) throw new Error('Missing source ' + item.source + ' in ' + region.id);
  }
  for (const mine of region.minerals) {
    for (const source of [mine.source,mine.material,mine.fracture]) {
      if (!source.includes('/Life/Mining/ShatterStone/StylizedGemstones/')) throw new Error('Unapproved ore asset: ' + source);
      const file=path.join(root,'Content',source.replace('/Game/','')+'.uasset');
      if (!fs.existsSync(file)) throw new Error('Missing ore asset: ' + file);
    }
  }
  for (const recipe of region.foods) {
    const key = recipe.ingredients.slice().sort().join('|');
    if (recipes.has(key)) throw new Error('Ambiguous ingredient multiset: ' + recipe.id + ' ' + key);
    recipes.add(key);
  }
  for (const craft of region.crafts) {
    const key = craft.ingredients.slice().sort().join('|');
    if (craft.ingredients.some(value => !value) || products.has(key))
      throw new Error('Invalid item recipe: ' + craft.id + ' ' + key);
    products.add(key);
  }
  const rates = region.fishing?.catches.map(fish => fish.weight);
  if (rates && rates.reduce((sum, weight) => sum + weight, 0) !== 100) throw new Error('Invalid fishing odds: ' + region.id);
}
const fishModels = new Set(data.regions.flatMap(region => region.fishing.catches.map(fish => fish.model)));
if (fishModels.size !== 41) throw new Error('Expected all 41 models, found ' + fishModels.size);
const output = path.join(root, 'Saved/LifeRebuild');
fs.mkdirSync(output, {recursive:true});
fs.writeFileSync(path.join(output, 'Catalog.json'), JSON.stringify(data, null, 2), 'utf8');
console.log('지역 %d · 채집 %d · 광물 %d · 작물 %d · 낚시 %d · 요리 %d · 아이템 제작 %d · 무기 %d',
  data.regions.length, data.regions.flatMap(r => r.resources).length,
  data.regions.flatMap(r => r.minerals).length, data.regions.flatMap(r => r.growth).length,
  data.regions.filter(r => r.fishing).length, recipes.size, products.size, data.weapons.length);
