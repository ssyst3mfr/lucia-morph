/* Build a wardrobe index from the locally installed game using SixNG's index.
 * Only kit/state IDs, donor model indices, and short labels go into the mod. */
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');
const [index, game, output] = process.argv.slice(2);
if (!index || !game || !output) throw Error('Usage: node outfit-index.cjs INDEX GAME OUTPUT');
const load = name => JSON.parse(fs.readFileSync(path.join(index, name + '.json'), 'utf8'));
function hash(text) {
    let h = 0;
    for (const c of Buffer.from(text.toLowerCase(), 'ascii')) {
        h += c;
        h += h << 10;
        h ^= h >>> 6;
    }
    h += h << 3;
    h ^= h >>> 11;
    return (h + (h << 15)) >>> 0;
}
const slotMap = new Map([...fs.readFileSync(path.join(output, 'MorphKitSlots.inc'), 'utf8')
    .matchAll(/\{(\d+)u,(\d+)u\}/g)].map(([,id,cat]) => [+id,+cat]));
const category = new Map();
function slots(name, ...tags) {
    for (const tag of tags) category.set(typeof tag === 'string' ? hash(tag) : tag, name);
}
slots('Hats','hats','caps','headwear','beanies',0x9925c067);
slots('Helmets','helmets',0x119f1244,0x25584db6);
slots('Masks','masks','mask','balaclavas',0xbf718b3a,0x7505ef42);
slots('Eyewear','glasses','sunglasses','eyewear',0xaa762282,0x7a4cdfc3);
slots('Bandanas','bandanas','headbands',0xb8f8d0ae,0x5438003c);
slots('Tops','shirts','tshirts','tanktops','tops','blouses','sweatshirts','hoodies','sweaters',0xb7174333,0x1b3e549c,0x70d4be6a,0x690ffee0);
slots('Outerwear','jackets','coats','vests','gilets',0xb82d0dba,0xac641c9a,0xf8bb65be);
slots('Pants','pants','bottoms','jeans','leggings',0x1d4c528a);
slots('Shorts','shorts');
slots('Skirts','skirts',0xa0e3ab7f);
slots('Dresses','dress','dresses',0xe067789f);
slots('OnePiece','fullbody','bodysuits','jumpsuits','outfits','suits','costume',0x3f50f104,0xac82ad6b);
slots('Swimwear','swimwear','swimsuit','bikinis',0x1fa32872);
slots('Underwear','underwear','bras','basetops','basebottoms','lingerie',0xa997270c,0x34596ce1,0x917311a8,0x768bc00a,0x4e347dc1,0xb26e035d,0x908852af,0xb4489362,0x96b79275);
slots('Footwear','shoes','boots','sneakers','heels','sandals','slippers',0xd7c6badd,0x777ec6ef);
slots('Socks','socks',0x7b420f92);
slots('Gloves','gloves',0xeabe0032);
slots('Bags','bags','backpacks',0xa0d27180,0x36f78b53);
slots('Neckwear','ties','scarves','neckwear',0x5fc29285);
slots('Jewelry','necklaces','earrings','watches','bracelets','rings','jewelry',0x284f1925,0xe42fa6f7,0x7fe84e9e,0x7939aa29,0x192e2c0b,0xc612ee21,0x30a19102);
slots('Piercings','piercings',0x1b2ae76c);
slots('Accessories','belts','accessories',0xcb9390d3,0xbcc9a791,0xf964bfb7,0x76f0e272,0xa478703e,0x23858dce);
slots('Hair','hair','hairstyles','wigs',0x864b03ae,0x50fa3613);
slots('HairColor','haircolor','haircolour');
slots('Brows','brows','eyebrows','browscolor','eyebrowcolor',0x7c50ad43,0x0242a48f);
slots('Lashes','lashes','eyelashes',0x83a664e7,0x637bc818);
slots('Makeup','makeup','makeupeyeshadow','makeupeyeliner','makeupblush','makeuplipstick','lipstick','blush','eyeshadow','eyeliner','mascara','facepaint');
slots('Nails','nails','fingernails','toenails',0xb7f3eca1,0xc9469a2b);
slots('Tattoos','tattoo','tattoos','tattooface',0xd45cc3ce,0x980c20e1,0x60db1bb0);
slots('Grillz','grillz','grills');
slots('FacialHair','beard','beards','mustache','moustache','stubble','beardcolor','mustachecolor');
slots('BodyHair','bodyhair','chesthair','armpithair','leghair');
const catalog = fs.readFileSync(path.join(__dirname,
    'third_party', 'vise', 'ped_catalog_data.hpp'), 'utf8');
const models = new Map();
const allModels = new Map();
let modelIndex = 0;
for (const [,name] of catalog.matchAll(/\{"([a-z0-9_]+)",\s*\d+u,\s*0x[a-f0-9]+ULL\}/gi)) {
    const index = modelIndex++;
    allModels.set(hash(name), { index, name });
    if (/_f_|^cs_|^ig_|^player_story000_00$/.test(name) && !/child|teen|nudity|naked/.test(name))
        models.set(hash(name), { index, name });
}
if (!models.size || modelIndex >= 65535) throw Error('Ped catalogue layout changed');
const peds = load('ped_models').by_model;
const entries = new Map(load('packs').entries.map(e => [e.off,e]));
const items = new Map();
const sources = new Map();
const variantLabels = new Map();
const drawableLabels = load('asset_drawables_v2').by_guid;
const paints = new Map();
function materialKey(signature) {
    if (!signature) return 0;
    if (!paints.has(signature)) paints.set(signature,paints.size+1);
    return paints.get(signature);
}
function drawableGuid(value) {
    return typeof value==='string' && /^[0-9a-f]{16}$/i.test(value) && !/^0+$/.test(value)
        ? value.toLowerCase() : '';
}
function shopFinish(item) {
    const s=item.styling||{};
    const color=s.colour_tag||'';
    const signature=[s.preset,s.tint_palette,s.tint_rows?.join(','),s.skins?.flat().join(','),color].map(x=>x||'');
    return {color,paint:signature.some(Boolean)?materialKey('shop:'+signature.join(':')):0};
}
const shopSlots = { Tops:'Tops', Bottoms:'Pants', Full:'OnePiece', Accessories:'Accessories',
    Hats:'Hats', Shoes:'Footwear', Hair:'Hair', Brows:'Brows', Lashes:'Lashes', Makeup:'Makeup',
    'Body Hair':'BodyHair', Beards:'FacialHair' };
function labelFor(text) {
    return text.replace(/[_]+/g, ' ').replace(/\s+/g,' ').replace(/^(.)/, c=>c.toUpperCase()).trim().slice(0,62);
}
function refine(cat, text) {
    if (cat==='Pants' && /\bjean|denim|pantsjean/.test(text)) return 'Jeans';
    if (cat==='Pants' && /\bshort|pantsshort/.test(text)) return 'Shorts';
    if (cat==='Accessories' || cat==='Hats' || cat==='OnePiece' || cat==='Tops') {
        return /helmet/.test(text)?'Helmets':/mask|balaclava/.test(text)?'Masks':
            /beanie|hatbucket|hatcap/.test(text)?'Hats':
            /glasses|shades|specs|goggles/.test(text)?'Eyewear':
            /boot|sneaker|shoes|sandal|heel/.test(text)?'Footwear':
            /nail/.test(text)?'Nails':/piercing/.test(text)?'Piercings':
            /necklace|bracelet|earrings|watch|ringsassort/.test(text)?'Jewelry':
            /bikini|swimsuit/.test(text)?'Swimwear':/lipstick|blush|eyeshadow|eyeliner/.test(text)?'Makeup':
            /dress/.test(text)&&cat==='OnePiece'?'Dresses':cat;
    }
    return cat;
}
const base = 0x44e21c90;
const invalidModel = 65535;
for (const item of load('shops_v1').items) {
    if (item.fit==='male' || !item.id_hash || !item.label) continue;
    const slot = slotMap.get(item.id_hash) || 0;
    const text = (item.label+' '+(item.drawable||'')).toLowerCase();
    if (/legacyhead|legacyped|(?:^|_)head_fr|genitals|nipples|bodyshape/.test(text)) continue;
    const group = category.get(slot) || (item.kind==='tattoo' ? (slot?'Tattoos':'') : shopSlots[item.slot]);
    if (!group || slot && !category.has(slot) && item.kind!=='tattoo') continue;
    const groupName = refine(group,text);
    const label = labelFor(item.label);
    const mesh=drawableGuid(item.asset_guid);
    const finish=shopFinish(item);
    variantLabels.set(item.id_hash,{group:groupName,label,mesh,...finish});
    if (item.shop_types?.length || item.kind!=='clothing') {
        const key = item.id_hash+':'+base;
        if(!items.has(key)) items.set(key,{id:item.id_hash,state:base,slot,group:groupName,label,model:invalidModel,outfit:0,shop:true,mesh,...finish});
    }
}
const fd = fs.openSync(path.join(game,'packs.rpf'),'r');
function readGroups(entry) {
    const bytes = Buffer.concat(entry.streams.map(([start,size,limit]) => {
        const compressed = Buffer.alloc(size);
        if (fs.readSync(fd,compressed,0,size,start)!==size) throw Error('Short wardrobe read');
        return zlib.inflateSync(compressed,{maxOutputLength:limit});
    }));
    const u32 = at => bytes.readUInt32LE(at);
    const u16 = at => bytes.readUInt16LE(at);
    const pointer = at => u32(at)&0x0fffffff;
    const blocks = [null], groups = new Map(), parents = new Map(), states = new Map();
    for(let i=pointer(40),j=0;j<u16(72);j++,i+=32)
        if((u32(i)===0xa9d57751&&u32(i+24)!==80)||(u32(i)===0x37e52277&&u32(i+24)!==184))
            throw Error('Wardrobe variant layout changed');
    for(let i=pointer(56),j=0;j<u16(76);j++,i+=16)
        blocks.push({type:u32(i),size:u32(i+4),start:pointer(i+8)});
    for(const block of blocks) {
        if(block?.type===0xf795e8ba) {
            for(let at=block.start;at+88<=block.start+block.size;at+=88) {
                const id=u32(at);
                parents.set(id,u32(at+4));
                // The wardrobe state's embedded asset starts at +8.
                const count=u32(at+8),ref=bytes.readBigUInt64LE(at+16);
                const stateBlock=blocks[Number(ref&4095n)],offset=Number(ref>>20n);
                const byName=new Map();
                if(count&&stateBlock?.type===0x37e52277&&count<=128&&offset+count*184<=stateBlock.size){
                    for(let n=0;n<count;++n){
                        const p=stateBlock.start+offset+n*184;
                        const key=u32(p);
                        const mesh=bytes.readBigUInt64LE(p+8);
                        const albedo=bytes.readBigUInt64LE(p+16);
                        const tint=u32(p+4);
                        byName.set(key,{mesh,albedo,tint});
                    }
                }
                states.set(id,{byName,preset:u32(at+36),palette:u32(at+28),tints:bytes.subarray(at+32,at+35).toString('hex')});
            }
        }
        if(block?.type!==0xa9d57751)continue;
        for(let at=block.start;at+80<=block.start+block.size;at+=80) {
            const count = u32(at+56), pool = blocks[u32(at+64)&4095];
            const offset = Number(bytes.readBigUInt64LE(at+64)>>20n);
            if(!count||pool?.type!==0x67e54cb2||offset+8*count>pool.size)continue;
            const start=pool.start+offset;
            groups.set(u32(at),Array.from({length:count},(_,i)=>[u32(start+8*i),u32(start+8*i+4)]));
        }
    }
    function visual(id,state){
        let mesh=0n,albedo=0n,tint=0,preset=0,palette=0,tints='';
        for(let i=0;id&&i<16;i++,id=parents.get(id)){
            const item=states.get(id);
            if(!item)break;
            const form=item.byName.get(state)||item.byName.get(base);
            if(form){mesh||=form.mesh;albedo||=form.albedo;tint||=form.tint;}
            preset||=item.preset;
            if(!palette&&item.palette){palette=item.palette;tints=item.tints;}
        }
        const paint=albedo||tint||preset||palette?materialKey('npc:'+ [albedo,tint,preset,palette,tints].join(':')):0;
        return {mesh:mesh?mesh.toString(16).padStart(16,'0'):'',paint};
    }
    return {groups,parents,visual};
}
try {
    for (const [model,{ index: modelAt, name }] of allModels) {
        const ped = peds[model];
        const entry = entries.get(ped?.resource);
        if (entry?.sub!=='7a') continue;
        const {groups,parents,visual} = readGroups(entry);
        const firstLook=ped.outfits.find(([,look])=>look)?.[1];
        if(firstLook)for(const id of parents.keys()){
            if(!id)continue;
            const old=sources.get(id);
            if(!old||(!old.preferred&&models.has(model)))
                sources.set(id,{outfit:firstLook,model:modelAt,preferred:models.has(model)});
        }
        if(!models.has(model))continue;
        for (const [kit,outfit] of ped.outfits) {
            if (!outfit) continue;
            const seen = new Set();
            function visit(group) {
                if(seen.has(group))return;
                seen.add(group);
                for(const [id,state] of groups.get(group)||[]) {
                    if(groups.has(id)){visit(id);continue;}
                    if(!id||!state)continue;
                    const slot = slotMap.get(id);
                    const cat = category.get(slot);
                    if(!cat)continue;
                    const key=id+':'+state, old=items.get(key);
                    if(old&&old.outfit)continue;
                    const direct=variantLabels.get(id);
                    const own=direct||variantLabels.get(parents.get(id));
                    const asset=visual(id,state);
                    const mesh=asset.mesh||own?.mesh||'';
                    const drawable=drawableLabels[mesh]?.[0]?.[0]||'';
                    const groupName=own?.group||refine(cat,drawable||name);
                    const label=own?.label||labelFor(drawable);
                    const sourceIsLucia=name==='player_story000_00';
                    items.set(key,{id,state,slot,group:groupName,label,model:modelAt,outfit,
                        shop:!!old?.shop||sourceIsLucia,mesh,
                        color:direct?.color||'',paint:direct?.paint||asset.paint});
                }
            }
            visit(kit);
        }
    }
} finally { fs.closeSync(fd); }
const rows=[...items.values()].sort((a,b)=>a.id-b.id||a.state-b.state);
if (rows.length<1000 || rows.filter(x=>x.outfit&&!x.shop).length<500)throw Error('Wardrobe index incomplete');
const c = text=>JSON.stringify(text).replace(/[\u0000-\u001f]/g,'');
const hex = n=>'0x'+n.toString(16).padStart(8,'0')+'u';
fs.writeFileSync(path.join(output,'OutfitItems.inc'),rows.map(x=>
    '{'+[hex(x.id),hex(x.state),hex(x.slot),hex(x.outfit),x.model,
    'Category::'+x.group,x.shop?'true':'false',c(x.label),'0x'+(x.mesh||'0')+'ull',x.paint||0,c(x.color||'')].join(',')+'},').join('\n')+'\n');
fs.writeFileSync(path.join(output,"OutfitSources.inc"),[...sources].sort(([a],[b])=>a-b)
    .map(([id,x])=>"{"+hex(id)+","+hex(x.outfit)+","+x.model+"},").join("\n")+"\n");
const counts={};
for(const x of rows)counts[x.group]=(counts[x.group]||0)+1;
console.log(rows.length+' kit/state pairs, '+rows.filter(x=>!x.shop).length+' NPC entries');
console.log(counts);


const garmentGroups=new Map();
for(const x of rows){
    if(!x.mesh)continue;
    const key=x.group+':'+x.mesh;
    garmentGroups.set(key,(garmentGroups.get(key)||0)+1);
}
console.log(rows.filter(x=>x.mesh).length+' entries with verified drawable, '+
    [...garmentGroups.values()].filter(n=>n>1).length+' shared-drawable groups');