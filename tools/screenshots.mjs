// Encode the test harness's unmodified Win32 client pixels as RGB PNGs.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {deflateSync,crc32} from 'node:zlib';
mkdirSync('docs/images',{recursive:true});
function be(n){const b=Buffer.alloc(4);b.writeUInt32BE(n);return b;}
function chunk(tag,bytes) {
    const data=Buffer.concat([Buffer.from(tag),bytes]);
    return Buffer.concat([be(bytes.length),data,be(crc32(data))]);
}
for(const name of ['designer','editor','options','about','controls','project','self']) {
    const raw=readFileSync('build/'+name+'.bgra');
    const width=raw.readInt32LE(),height=raw.readInt32LE(4);
    const image=Buffer.alloc((1+width*3)*height);
    for(let y=0;y<height;y++)for(let x=0;x<width;x++) {
        const src=8+4*(y*width+x),dst=y*(1+3*width)+1+3*x;
        for(let c=0;c<3;c++)image[dst+c]=raw[src+2-c];
    }
    writeFileSync('docs/images/'+name+'.png',Buffer.concat([
        Buffer.from('89504e470d0a1a0a','hex'),
        chunk('IHDR',Buffer.concat([be(width),be(height),Buffer.from([8,2,0,0,0])])),
        chunk('IDAT',deflateSync(image)),chunk('IEND',Buffer.alloc(0))
    ]));
}
