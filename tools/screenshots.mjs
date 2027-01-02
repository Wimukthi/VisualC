// Encode the test harness's unmodified Win32 client pixels as RGB PNGs.
import {readFileSync,writeFileSync,mkdirSync,readdirSync,statSync} from 'node:fs';
import {deflateSync,crc32} from 'node:zlib';
mkdirSync('docs/images',{recursive:true});
function be(n){const b=Buffer.alloc(4);b.writeUInt32BE(n);return b;}
function chunk(tag,bytes) {
    const data=Buffer.concat([Buffer.from(tag),bytes]);
    return Buffer.concat([be(bytes.length),data,be(crc32(data))]);
}
// The extension test builds its sample IDE under an isolated source root.
const example=readdirSync('build').filter(d=>/^fixture\d+_\d+$/.test(d))
    .map(d=>'build/'+d+'/build/extensions.bgra')
    .map(file=>({file,time:statSync(file,{throwIfNoEntry:false})?.mtimeMs||0}))
    .sort((a,b)=>b.time-a.time)[0];
if(!example?.time) throw Error('Run check.cmd with VISUALC_DOCS=1 to capture the extension example');
const names=['designer','editor','about','controls','project','self','shell-design','dialog-design','extensions',
    'options','options-editor','options-colors','options-errors','options-designer','options-projects','functions','events','quickfix','problems','suggest','scheme',
    'properties','booking','bookbox','msgbox','inputbox','gallery','gallery2','gallery-light','gallery-design','widgets','newproject','console','service','safety','mistake','lesson','lesson-catch','lesson-circles','dlg-control','dlg-form','dlg-menu','replace','dock-bottom','customize','log','closed','looks','looks-app'];
// Encode a rectangle of BGRA pixels. Left and top default to the whole picture.
function encode(raw,name,x0=0,y0=0,x1=raw.readInt32LE(),y1=raw.readInt32LE(4)) {
    const stride=raw.readInt32LE(),width=x1-x0,height=y1-y0,image=Buffer.alloc((1+width*3)*height);
    for(let y=0;y<height;y++) for(let x=0;x<width;x++) {
        const src=8+4*((y+y0)*stride+x+x0),dst=y*(1+3*width)+1+3*x;
        for(let c=0;c<3;c++) image[dst+c]=raw[src+2-c];
    }
    writeFileSync('docs/images/'+name+'.png',Buffer.concat([
        Buffer.from('89504e470d0a1a0a','hex'),
        chunk('IHDR',Buffer.concat([be(width),be(height),Buffer.from([8,2,0,0,0])])),
        chunk('IDAT',deflateSync(image,{level:9})),chunk('IEND',Buffer.alloc(0))
    ]));
}
for(const name of names) {
    if(process.argv.includes('--extensions-only') && name!=='extensions') continue;
    encode(readFileSync(name==='extensions'?example.file:'build/'+name+'.bgra'),name);
}
// One picture for each control, cut out of the gallery window.
const galleries=['build/gallery.bgra','build/gallery2.bgra'].map(f=>readFileSync(f)),boxes=new Map();
for(const line of readFileSync('build/gallery.map','utf8').trim().split(/\r?\n/)) {
    const [kind,...at]=line.split(' '),[l,t,r,b]=at.map(Number),old=boxes.get(kind);
    boxes.set(kind,old?[Math.min(old[0],l),Math.min(old[1],t),Math.max(old[2],r),Math.max(old[3],b)]:[l,t,r,b]);
}
for(const [kind,[l,t,r,b]] of boxes) {
    const [name,second]=kind.split('@'),from=galleries[second?1:0],right=from.readInt32LE(),bottom=from.readInt32LE(4);
    encode(from,'control-'+name.toLowerCase(),Math.max(0,l-14),Math.max(0,t-14),Math.min(right,r+14),Math.min(bottom,b+14));
}
