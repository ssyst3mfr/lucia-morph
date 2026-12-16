// Read the included clothing layers from the local wardrobe metadata, using
// SixNG's index and 0x7a pool reference format. Output numeric kit/state keys only.
const fs=require('node:fs'),path=require('node:path'),z=require('node:zlib');
const dir=process.env.SIXNG_INDEX;
const models=require(path.join(dir,'ped_models.json')).by_model;
const entries=new Map(require(path.join(dir,'packs.json')).entries.map(e=>[e.off,e]));
const slots=new Map([...fs.readFileSync('MorphKitSlots.inc','utf8').matchAll(/\{(\d+)u,(\d+)u\}/g)].map(([,id,cat])=>[+id,+cat]));
const base=new Set([0x768bc00a,0xa997270c,0x34596ce1,0x4e347dc1,0x1fa32872,0xb26e035d,0x908852af]);
const fd=fs.openSync(path.join(process.env.GAME_DIR,'packs.rpf'),'r');
const rows=[];
function parse(entry){
    const b=Buffer.concat(entry.streams.map(([start,c,u])=>{
        const data=Buffer.alloc(c);
        if(fs.readSync(fd,data,0,c,start)!==c)throw Error('short read');
        return z.inflateSync(data,{maxOutputLength:u});
    }));
    const u=i=>b.readUInt32LE(i),sh=i=>b.readUInt16LE(i),ptr=i=>u(i)&0x0fffffff;
    const blocks=[null],groups=new Map();
    for(let i=ptr(40),j=0;j<sh(72);j++,i+=32)
        if(u(i)===0xa9d57751&&u(i+24)!==80)throw Error('variation layout');
    for(let i=ptr(56),j=0;j<sh(76);j++,i+=16)
        blocks.push({type:u(i),start:ptr(i+8),size:u(i+4)});
    for(const block of blocks){
        if(block?.type!==0xa9d57751)continue;
        for(let x=block.start;x+80<=block.start+block.size;x+=80){
            const count=u(x+56),pool=blocks[u(x+64)&4095];
            const off=Number(b.readBigUInt64LE(x+64)>>20n);
            if(!count||pool?.type!==0x67e54cb2||off+8*count>pool.size)continue;
            const pos=pool.start+off;
            groups.set(u(x),Array.from({length:count},(_,i)=>[u(pos+8*i),u(pos+8*i+4)]));
        }
    }
    return groups;
}
try{
    for(const [model,{resource,outfits}] of Object.entries(models)){
        const e=entries.get(resource);
        if(!e||e.sub!=='7a')continue;
        const groups=parse(e),seen=new Set();
        for(const [kit,look] of outfits){
            if(!look||seen.has(look))continue;
            seen.add(look);
            const pieces=new Map(),visited=new Set();
            function visit(key){
                if(visited.has(key))return;
                visited.add(key);
                for(const [id,state] of groups.get(key)||[]){
                    if(groups.has(id))visit(id);
                    else if(base.has(slots.get(id))&&state)pieces.set(id,state);
                }
            }
            visit(kit);
            for(const [id,state] of pieces)rows.push('{'+model+'u,'+look+'u,'+id+'u,'+state+'u},');
        }
    }
}finally{fs.closeSync(fd);}
if(!rows.length)throw Error('No underlayers indexed');
console.log('Wardrobe layer records:',rows.length);
fs.writeFileSync('MorphLayers.inc',rows.join('\n'));
