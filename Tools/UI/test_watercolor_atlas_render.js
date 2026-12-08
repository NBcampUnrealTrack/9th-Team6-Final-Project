// Test generated AtlasRebuild markup in isolated DOM stubs, without writing K:.
const fs=require('fs'), path=require('path'), vm=require('vm');
const input=JSON.parse(fs.readFileSync(0,'utf8'));
const atlas=input.atlas;
const scripts=['project-data.js','watercolor-icon-overrides.js','design.js','life-regional-plan.js',
  'skill-catalog.js','boss-design.js','boss-showcase-plan.js','boss-looks.js',
  '../Scenario/ProductionAtlas/dist/weapon-variants.js','weapon-equipment.js','workshop-redesign.js',
  'cook-expansion.js','cook-banquets.js','cook-regional-processing.js','cook-regions.js',
  'atlas-ranch-rules.js','weapon-region-rebalance.js','stat-config.js','atlas-rules.js',
  'atlas-game-values.js','recipe-art.js'];

function render(page, source, withIcons=true) {
  const app={innerHTML:'',addEventListener(){},querySelector(){return null}};
  const ctx={console,URLSearchParams,location:{hash:'#'+page},
    document:{querySelector:()=>app,querySelectorAll:()=>[],title:''},
    addEventListener(){},scrollTo(){}};
  ctx.window=ctx;
  vm.createContext(ctx);
  for(const file of scripts)
    vm.runInContext(fs.readFileSync(path.resolve(atlas,file),'utf8'),ctx,{filename:file});
  ctx.ATLAS_RULES_VIEW={enhancement:()=>''};
  if(withIcons) {
    for(const id of ['ITM_FSH_NEW_R01_01','ITM_NEW_R01_RANCH_01','EQP_WPN_SWORD_001',
      'ITM_PLAN_PROCESS_0','ITM_PLAN_MIX_CRAFT_001']) ctx.IC_WATERCOLOR_ICONS[id]='Test';
  } else ctx.IC_WATERCOLOR_ICONS={};
  vm.runInContext(source,ctx,{filename:'atlas.js'});
  return {html:app.innerHTML, ctx};
}
function expect(ok, description) { if(!ok) throw new Error(description); console.log('OK',description); }
const page=(name)=>render(name,input.patched,true);
let x=page('gather');
expect(x.html.includes('watercolor-resource-icon'),'gather retains original preview and has item icon');
x=page('mine');
expect(x.html.includes('watercolor-resource-icon')&&x.html.includes('ore-r01-01-1.webp'),'mine keeps mesh photo and displays icon');
x=page('farm');
expect(x.html.includes('icons/watercolor/ITM_NEW_CROP_R01_01.png'),'farm crop icon');
x=page('fish');
expect(x.html.includes('icons/watercolor/ITM_FSH_NEW_R01_01.png')&&x.html.includes('red_eye_fish-1.webp'),'fish icon and existing fish photo');
expect(x.html.includes('icons/watercolor/ITM_NEW_R01_M01.png'),'fishing water item icon');
x=page('cook');
expect(x.html.includes('icons/watercolor/ITM_PLAN_PROCESS_0.png')&&x.html.includes('watercolor-recipe-result'),'cooking result icon');
expect(x.html.includes('recipe-result-icon'),'unmapped recipes keep original result art');
x=page('craft');
expect(x.html.includes('icons/watercolor/ITM_PLAN_MIX_CRAFT_001.png'),'craft result icon');
x=page('ranch');
expect(x.html.includes('icons/watercolor/ITM_NEW_R01_RANCH_01.png')&&x.html.includes('sk_chicken-2240e550.webp'),'ranch output icon and existing animal photo');
x=page('weapons');
expect(x.html.includes('icons/watercolor/EQP_WPN_SWORD_001.png')&&x.html.includes('weapon-gallery-image'),'weapon item icon and existing mesh photo');
const before=render('build',input.original,true).html, after=render('build',input.patched,true).html;
expect(before===after,'construction page unchanged');
