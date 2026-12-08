const fs=require('fs'),vm=require('vm'),path=require('path');
const atlas='K:/CLASS/AtlasStorage_20261205/Docs/AtlasRebuild';
const ctx={window:{},console,URLSearchParams,Map,Set};ctx.window.window=ctx.window;vm.createContext(ctx);
const html=fs.readFileSync(path.join(atlas,'index.html'),'utf8');
for(const m of html.matchAll(/<script defer src="([^"]+)"/g)){
 if(m[1]==='atlas.js')break;
 if(m[1].includes('user-placement-'))continue;
 try{vm.runInContext(fs.readFileSync(path.resolve(atlas,m[1]),'utf8'),ctx,{filename:m[1]});}
 catch(e){throw new Error(m[1]+': '+e.message);}
}
const pets=ctx.window.PROJECT_DATA.regions.flatMap(r=>r.monsters.map(m=>({id:m.id,name:m.name,region:r.id,image:path.resolve(atlas,m.atlasPortrait),note:m.portraitNote})));
const achievements=ctx.window.ATLAS_RULES.achievements.filter(x=>JSON.stringify(x).includes('사육'));
const out='K:/CLASS/ProjectWorkBackups/PetGenetics_20261207';fs.writeFileSync(path.join(out,'AtlasPetExport.json'),JSON.stringify({pets,achievements},null,2));
console.log(JSON.stringify({pets:pets.length,missing:pets.filter(p=>!fs.existsSync(p.image)),achievementCount:achievements.length}));
