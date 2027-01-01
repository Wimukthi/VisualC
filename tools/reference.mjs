// Development only. Keep the published reference synchronized with C and RC.
import fs from 'node:fs';
const read=file=>fs.readFileSync(file,'utf8').replaceAll('\r','');
const matches=(file,re)=>[...read(file).matchAll(re)];
const version=read('version.h').match(/#define VC_VERSION "([^"]+)"/)[1];
const controls=matches('ide/Main.c',/\{L"([^"]+)",L"([^"]+)",L"[^"]*",L"([^"]+)",(\d+),(\d+)\}/g);
const menu=matches('ide/shell.inc',/static const Action (\w+)Menu\[\]=\{([\s\S]*?)\{0\}\};/g);
const api=matches('build.c',/(?:const wchar_t \*|void \*|void |long |int )ui_\w+\([^)]*\);/g);
const fields=matches('assets/VisualC.rc',/(?:LTEXT|AUTOCHECKBOX) "([^"]+)"[^\n]*/g);
if(controls.length<22 || menu.length<11 || api.length<20 || fields.length<20) throw Error('Review changed reference declarations');
let doc='# VisualC '+version+'  /  Reference\n\n[Guide](README.md) · [Settings](settings.md) · [Build and release](development.md)\n\n';
doc+='Generated from the toolbox, menu tables, dialog templates, and public C declarations. Run `node tools/reference.mjs` after changing them.\n\n';
doc+='## Controls\n\n| Control | Suggested name | Default event | Size in DIP |\n|---|---|---|---|\n';
for(const [,kind,base,event,w,h] of controls) doc+='| '+kind+' | `'+base+'1` | '+event+' | '+w+' × '+h+' |\n';
doc+='\n## Commands\n\n| Menu | Command | Shortcut |\n|---|---|---|\n';
for(const [,key,body] of menu.slice(0,11)) {
    for(const [,name,shortcut] of body.matchAll(/\{[^,{}]+,L"([^"]+)"(?:,L"([^"]*)")?/g))
        doc+='| '+key[0].toUpperCase()+key.slice(1)+' | '+name+' | '+(shortcut||'')+' |\n';
}
doc+='\n## Dialog fields\n\n';
for(const [,item] of fields) { if(item==='VisualC') break; if(!item.includes(' / ') && !item.includes('   ') && item!=='.exe')doc+='- '+item+'\n'; }
doc+='\n## Runtime interface\n\nDeclarations generated in `Main.ui.h`. Database and ActiveX helpers require their corresponding control in the project.\n\n```c\n'+api.map(x=>x[0]).join('\n')+'\n```\n';
const file='docs/reference.md';
if(process.argv.includes('--check')) {
    if(read(file)!==doc) throw Error('Stale reference. Run node tools/reference.mjs');
    for(const path of ['README.md',...fs.readdirSync('docs').filter(f=>f.endsWith('.md')).map(f=>'docs/'+f)]) {
        const dir=path.startsWith('docs/')?'docs/':'';
        for(const [,dest] of matches(path,/\]\(([^)# ]+)/g)) if(!dest.includes('://') && !fs.existsSync(dir+dest)) throw Error(path+' links to missing '+dest);
    }
} else fs.writeFileSync(file,doc);
