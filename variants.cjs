// Index only the outfit identifiers. SixNG keys models by lowercase joaat.
const fs=require('node:fs'),path=require('node:path');
const db=JSON.parse(fs.readFileSync(path.join(process.env.SIXNG_INDEX,'ped_models.json'))).by_model;
const rows=[];
for(const [model,entry] of Object.entries(db)){
    // SixNG rows: [variation kit id, outfit type used by the game, scale].
    const ids=[...new Set(entry.outfits.map(x=>x[1]).filter(Boolean))];
    for(const id of ids) rows.push('{'+model+'u,'+id+'u},');
}
if(!rows.length) throw Error('Empty outfit index');
fs.writeFileSync('MorphVariants.inc',rows.join('\n'));
