"""Non-destructively wire applied inventory icons into AtlasRebuild life pages.

By default this is a dry run against the atlas. Pass --apply to save the exact
previous atlas.js and watercolor-icons.css on K: and write the checked patch.
The separate IC_WATERCOLOR_ICONS manifest and image files are not modified.
"""
import argparse
from datetime import datetime
import json
from pathlib import Path
import shutil
import subprocess

ROOT = Path(r'K:\CLASS\AtlasStorage_20261205\Docs\AtlasRebuild')
BACKUPS = Path(r'K:\CLASS\ProjectWorkBackups\AtlasWatercolorRender')
MARKER = '/* IC_WATERCOLOR_LIFE_RENDER_V1 */'
STYLE_MARKER = '/* IC_WATERCOLOR_LIFE_RENDER_STYLES_V1 */'

HELPERS = r'''  /* IC_WATERCOLOR_LIFE_RENDER_V1 */
  // Only use specifically applied icons; keep every original image/fallback.
  const watercolorUrl=id=>id&&window.IC_WATERCOLOR_ICONS?.[id]
    ? `icons/watercolor/${encodeURIComponent(id)}.png` : '';
  const watercolorInline=(id,name)=>{
    const url=watercolorUrl(id);
    return url?`<img class="watercolor-inline-icon" src="${esc(url)}" alt="${esc(name||'아이템')} 아이콘" loading="lazy" onerror="this.remove()">`:'';
  };
  const watercolorCard=(id,name)=>{
    const url=watercolorUrl(id);
    return url?`<div class="watercolor-resource-icon"><img src="${esc(url)}" alt="${esc(name||'아이템')} 아이콘" loading="lazy" onerror="this.parentElement.remove()"><span>아이템 아이콘</span></div>`:'';
  };
  const watercolorRanch=(item)=>{
    const url=watercolorUrl(item?.id);
    if(!url)return image(item?.icon,item?.name);
    return `<img class="mini-img" src="${esc(url)}" alt="${esc(item?.name||'아이템')}" loading="lazy" data-fallback="${esc(item?.icon||'')}" onerror="this.onerror=null;if(this.dataset.fallback&&this.dataset.fallback!==this.getAttribute('src'))this.src=this.dataset.fallback;else this.remove()">`;
  };
  const watercolorRecipeArt=(rec)=>{
    const id=live?.recipe[rec.id]?.result?.ItemID||rec.outputItemId;
    const url=watercolorUrl(id), fallback=window.ATLAS_RECIPE_ART(rec);
    return url?`<span class="watercolor-recipe-result"><img src="${esc(url)}" alt="${esc(rec.name)} 결과 아이콘" loading="lazy" onerror="this.hidden=true;this.nextElementSibling.hidden=false"><span hidden>${fallback}</span></span>`:fallback;
  };
'''

STYLES = r'''
/* IC_WATERCOLOR_LIFE_RENDER_STYLES_V1 */
.watercolor-inline-icon{display:inline-block;width:28px;height:28px;object-fit:contain;vertical-align:middle;margin-right:.35rem;border-radius:6px;background:#eeeaf1}
.watercolor-recipe-result{display:grid;place-items:center;width:76px;height:76px;flex:none;border-radius:14px;background:#eeeaf1}
.watercolor-recipe-result>img{width:100%;height:100%;object-fit:contain;border-radius:14px}
'''

def replace_once(text, old, new, label):
    count = text.count(old)
    if count != 1:
        raise ValueError(f'{label}: expected one match, found {count}; no files changed')
    return text.replace(old, new, 1)

def patch_js(text):
    if MARKER in text:
        return text, False
    text = replace_once(text,
        '  const itemByID=new Map(data.items.map(item=>[item.id,item]));\n',
        '  const itemByID=new Map(data.items.map(item=>[item.id,item]));\n' + HELPERS,
        'helper insertion')
    text = replace_once(text,
        '${image(f.photos[0],f.name)}<div class="body"><h3>${esc(f.name)}</h3>',
        '${image(f.photos[0],f.name)}<div class="body">${watercolorCard(f.item?.id,f.name)}<h3>${esc(f.name)}</h3>',
        'fish card')
    text = replace_once(text, 'actualItem(c.fish.item)',
        "watercolorInline(c.fish.item?.id,c.fish.item?.name)+actualItem(c.fish.item)",
        'fish schedule')
    text = replace_once(text, 'actualItem(t.item)',
        'watercolorInline(t.item?.id,t.item?.name)+actualItem(t.item)',
        'fishing water items')
    text = replace_once(text,
        '  const sourceParts=items=>items.map(p=>`<li><strong>${esc(p.name)}</strong>',
        '  const sourceParts=(items,showIcons=true)=>items.map(p=>`<li>${showIcons?watercolorInline(p.id,p.name):\'\'}<strong>${esc(p.name)}</strong>',
        'ingredient text')
    text = replace_once(text, '${sourceParts(t.materials)}',
        "${sourceParts(t.materials,s.name!=='건축대')}",
        'keep construction station unchanged')
    text = replace_once(text,
        "unlock:saved.locked?'레시피를 발견해야 해금':'설비·숙련 조건을 충족하면 제작',outputCount:saved.result.Count??rec.outputCount",
        "unlock:saved.locked?'레시피를 발견해야 해금':'설비·숙련 조건을 충족하면 제작',outputItemId:saved.result.ItemID??rec.outputItemId,outputCount:saved.result.Count??rec.outputCount",
        'actual recipe output ID')
    old = '${window.ATLAS_RECIPE_ART(rec)}${recipeIngredients(rec)}'
    if text.count(old) != 2:
        raise ValueError('recipe artwork: expected two matches; no files changed')
    text = text.replace(old, '${watercolorRecipeArt(rec)}${recipeIngredients(rec)}')
    text = replace_once(text,
        '<div class="weapon-card-info">\n',
        '<div class="weapon-card-info">\n        ${watercolorCard(w.item,w.name)}\n',
        'weapon card')
    text = replace_once(text, 'image(o.icon,o.name)+actualItem(o)',
        'watercolorRanch(o)+actualItem(o)', 'ranch output')
    return text, True

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--atlas', type=Path, default=ROOT)
    parser.add_argument('--backup-dir', type=Path, default=BACKUPS)
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    js = args.atlas / 'atlas.js'
    css = args.atlas / 'watercolor-icons.css'
    js_bytes, css_bytes = js.read_bytes(), css.read_bytes()
    old_js = js_bytes.decode('utf-8').replace('\r\n', '\n')
    old_css = css_bytes.decode('utf-8').replace('\r\n', '\n')
    new_js, changed = patch_js(old_js)
    if (MARKER in old_js) != (STYLE_MARKER in old_css):
        raise ValueError('Partial previous patch detected; no files changed')
    new_css = old_css if STYLE_MARKER in old_css else old_css.rstrip() + '\n' + STYLES
    proc = subprocess.run(['node', '--check', '-'], input=new_js.encode('utf-8'), capture_output=True)
    if proc.returncode:
        raise ValueError('JavaScript syntax check failed: ' + proc.stderr.decode('utf-8', 'replace'))
    print('JavaScript syntax: OK; render patch:', 'ready' if changed else 'already applied')
    test = Path(__file__).with_name('test_watercolor_atlas_render.js')
    payload = json.dumps({'atlas': str(args.atlas), 'original': old_js, 'patched': new_js}, ensure_ascii=False)
    check = subprocess.run(['node', str(test)], input=payload.encode('utf-8'), capture_output=True)
    if check.returncode:
        raise ValueError('Atlas render checks failed: ' + check.stderr.decode('utf-8', 'replace')[-4000:])
    print(check.stdout.decode('utf-8').strip())
    if not args.apply or not changed:
        print('Dry run only; no atlas files written.' if not args.apply else 'No changes required.')
        return
    if args.atlas.drive.upper() != 'K:' or args.backup_dir.drive.upper() != 'K:':
        raise ValueError('Atlas and backups must remain on K:')
    backup = args.backup_dir / datetime.now().strftime('%Y%m%d-%H%M%S-%f')
    backup.mkdir(parents=True, exist_ok=False)
    shutil.copy2(js, backup / js.name)
    shutil.copy2(css, backup / css.name)
    js_newline = '\r\n' if b'\r\n' in js_bytes else '\n'
    css_newline = '\r\n' if b'\r\n' in css_bytes else '\n'
    js.write_bytes(new_js.replace('\n', js_newline).encode('utf-8'))
    css.write_bytes(new_css.replace('\n', css_newline).encode('utf-8'))
    print('Applied; originals saved at', backup)

if __name__ == '__main__':
    main()
