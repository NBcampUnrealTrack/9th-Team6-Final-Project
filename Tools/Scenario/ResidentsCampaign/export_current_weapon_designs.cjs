const fs=require('fs'),vm=require('vm'),path=require('path');
const atlas='K:/CLASS/AtlasStorage_20261205/Docs/AtlasRebuild';
const ctx={window:{},console,URLSearchParams,Map,Set};ctx.window.window=ctx.window;vm.createContext(ctx);
for(const m of fs.readFileSync(path.join(atlas,'index.html'),'utf8').matchAll(/<script defer src="([^"]+)"/g)){
 if(m[1]==='atlas.js')break;
 if(m[1].includes('user-placement-'))continue;
 vm.runInContext(fs.readFileSync(path.resolve(atlas,m[1]),'utf8'),ctx,{filename:m[1]});
}
const rows=ctx.window.ATLAS_WORKSHOP_REDESIGN.weapons;
fs.writeFileSync('K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/CurrentAtlasWeapons.json',JSON.stringify(rows,null,2));
console.log(JSON.stringify(rows.map(w=>({family:w.family,tier:w.tier,name:w.name,mesh:w.mesh})),null,2));
