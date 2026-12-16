// Build-time lookup for generic wardrobe slots, using SixNG's index files.
// Only numeric kit/category pairs. No models, textures or game files exported.
// Format references: SixNG meta7a.rs and wardrobe.rs, 1.0.2.1 wardrobe schema.
const fs = require('node:fs');
const path = require('node:path');
const {inflateSync} = require('node:zlib');
const index = process.env.SIXNG_INDEX;
const load = name => JSON.parse(fs.readFileSync(path.join(index, name+'.json')));
const offsets = new Set(Object.values(load('ped_models').by_model).map(m => m.resource));
const defs = load('packs').entries.filter(e => offsets.has(e.off) && e.kind==='resource' && e.sub==='7a');
if (!defs.length || defs.length!==offsets.size) throw Error('Wardrobe index incomplete');
const kits = new Map(), parents = new Map();
const fd=fs.openSync(path.join(process.env.GAME_DIR,'packs.rpf'),'r');
try {
    for (const e of defs) {
        const b=Buffer.concat(e.streams.map(([start,c,u])=>{
            const data=Buffer.alloc(c);
            if(fs.readSync(fd,data,0,c,start)!==c) throw Error('Short read');
            const raw=inflateSync(data,{maxOutputLength:u});
            if(raw.length!==u) throw Error('Unexpected stream length');
            return raw;
        }));
        const u=i=>b.readUInt32LE(i), sh=i=>b.readUInt16LE(i), ptr=i=>u(i)&0x0fffffff;
        let size=0;
        for(let i=ptr(40),j=0;j<sh(72);j++,i+=32)
            if(u(i)===0xf795e8ba) size=u(i+24);
        if(!size) continue;
        if(size!==88) throw Error('Changed item layout');
        for(let i=ptr(56),j=0;j<sh(76);j++,i+=16){
            if(u(i)!==0xf795e8ba) continue;
            const start=ptr(i+8),count=Math.floor(u(i+4)/size);
            for(let k=0;k<count;k++){
                const x=start+k*size, id=u(x), cat=u(x+24);
                if(!id) continue;
                if(kits.has(id)&&kits.get(id)!==cat) throw Error('Ambiguous kit category');
                kits.set(id,cat);
                if(u(x+4)) parents.set(id,u(x+4));
            }
        }
    }
} finally {fs.closeSync(fd);}
for(const [id,cat] of kits){
    if(cat) continue;
    let parent=parents.get(id);
    for(let i=0;i<16 && parent;i++){
        if(kits.get(parent)){kits.set(id,kits.get(parent));break;}
        parent=parents.get(parent);
    }
}
const rows=[...kits].filter(([,cat])=>cat).sort(([a],[b])=>a-b);
const counts=[0x378ad10c,0x3817131d,0x44925bfd].map(c=>rows.filter(([,v])=>v===c).length);
if(counts.includes(0)) throw Error('Required categories missing');
console.log('Wardrobes:',defs.length,'classified kits:',rows.length,'head/upper/lower:',counts);
fs.writeFileSync('MorphKitSlots.inc',rows.map(([id,c])=>'{'+id+'u,'+c+'u},').join('\n'));
