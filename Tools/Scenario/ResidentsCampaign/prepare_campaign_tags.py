"""Register authored cooldown and local activity tags before starting the editor."""
from common import *
path=ROOT/'Config/DefaultGameplayTags.ini'
text=path.read_text(encoding='utf-8-sig')
tags={'IC.Cooldown.'+s['id'] for s in read_json(WORK/'skills_authored.json')}
tags|={'IC.Life.Activity.'+p['activity'] for p in read_json(WORK/'characters_authored.json')}
added=[]
for tag in sorted(tags):
    if f'Tag="{tag}"' not in text:
        text+=f'\n+GameplayTagList=(Tag="{tag}",DevComment="Campaign NPC lifecycle and skills")'
        added.append(tag)
path.write_text(text.rstrip()+'\n',encoding='utf-8')
print('Registered',len(added),'campaign tags.')
