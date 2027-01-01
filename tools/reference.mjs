// Development only. Keep the published reference synchronized with the C source and designer forms.
import fs from 'node:fs';
const read=file=>fs.readFileSync(file,'utf8').replaceAll('\r','');
const matches=(file,re)=>[...read(file).matchAll(re)];
const version=read('version.h').match(/#define VC_VERSION "([^"]+)"/)[1];
const controls=matches('ide/Main.c',/\{L"([^"]+)",L"([^"]+)",L"[^"]*",L"([^"]+)",(\d+),(\d+)\}/g);
// Mirror the generator's stable X/Y ordering. Keep the command key separate
// from its label because a context menu can have a different caption.
const form=name=>read('ide/'+name+'.form').trimEnd().split('\n').slice(1).map(line=>{
    const [kind,name,x,y,,,flags,,...words]=line.split(' ');
    return {kind,name,x:+x,y:+y,command:flags.split(':')[1],text:words.join(' ')};
});
const menu=form('MenuBar').sort((a,b)=>a.x-b.x);
const commands=new Map(matches('ide/commands.def',/^COMMAND\((\w+),[^,]+,"([^"]+)","([^"]*)"\)/gm)
    .map(([,key,text,shortcut])=>[key,{text,shortcut}]));
// Numbered designer files register themselves just as they do in generate.c.
// Register actions first so a menu can point to a later command.
const custom=fs.readdirSync('ide').sort((a,b)=>a.localeCompare(b,"en",{numeric:true})).flatMap(file=>{
    const m=/^(Custom(\d{2,})(Pane|Menu|Bar|Command))\.form$/.exec(file);
    if(!m) return [];
    const text=read('ide/'+file).split('|',1)[0];
    if(m[3]!=='Menu') commands.set('custom'+m[2],{text,shortcut:''});
    return [{file:m[1],kind:m[3],text}];
});
for(const row of custom) if(row.kind==='Menu') menu.push(row);
const builtins=new Map();
for(const file of fs.readdirSync('ide').filter(f=>f.endsWith('.form')&&!f.startsWith('Custom'))) {
    const role=read('ide/'+file).split('\n')[0].match(/ @menu \d+ (\w+)/);
    if(role) builtins.set(role[1],file.slice(0,-5));
}
const api=matches('build.c',/(?:const wchar_t \*|void \*|void |long |int )ui_\w+\([^)]*\);/g);
const fields=['Project','Settings'].flatMap(form).filter(c=>['Label','CheckBox'].includes(c.kind));
if(controls.length<22 || menu.length<11 || api.length<20 || fields.length<20) throw Error('Review changed reference declarations');
let doc='# VisualC '+version+'  /  Reference\n\n[Guide](README.md) · [Settings](settings.md) · [Build and release](development.md)\n\n';
doc+='Generated from the toolbox, menu forms, dialog forms, and public C declarations. Run `node tools/reference.mjs` after changing them.\n\n';
doc+='## Controls\n\n| Control | Suggested name | Default event | Size in DIP |\n|---|---|---|---|\n';
for(const [,kind,base,event,w,h] of controls) doc+='| '+kind+' | `'+base+'1` | '+event+' | '+w+' × '+h+' |\n';
doc+='\n## Commands\n\n| Menu | Command | Shortcut |\n|---|---|---|\n';
for(const heading of menu) {
    const file=heading.file || builtins.get(heading.name);
    for(const row of form(file).sort((a,b)=>a.y-b.y)) {
        if(row.kind==='Label') continue;
        const action=commands.get(row.command);
        if(!action) throw Error('Unknown action in '+file+' '+row.command);
        doc+='| '+heading.text+' | '+(row.text||action.text)+' | '+action.shortcut+' |\n';
    }
}
if(custom.length) {
    doc+='\n## Designer additions\n\n| Type | Title | Source |\n|---|---|---|\n';
    for(const c of custom) doc+='| '+c.kind+' | '+c.text+' | ['+c.file+'](../ide/'+c.file+'.form) |\n';
}
doc+='\n## Dialog fields\n\n';
for(const {text:item} of fields) { if(!item.includes(' / ') && !item.includes('   ') && item!=='.exe')doc+='- '+item+'\n'; }
doc+='\n## Runtime interface\n\nDeclarations generated in `Main.ui.h`. Database and ActiveX helpers require their corresponding control in the project.\n\n```c\n'+api.map(x=>x[0]).join('\n')+'\n```\n';
const file='docs/reference.md';
if(process.argv.includes('--check')) {
    if(read(file)!==doc) throw Error('Stale reference. Run node tools/reference.mjs');
    for(const path of ['README.md',...fs.readdirSync('docs').filter(f=>f.endsWith('.md')).map(f=>'docs/'+f)]) {
        const dir=path.startsWith('docs/')?'docs/':'';
        for(const [,dest] of matches(path,/\]\(([^)# ]+)/g)) if(!dest.includes('://') && !fs.existsSync(dir+dest)) throw Error(path+' links to missing '+dest);
    }
} else fs.writeFileSync(file,doc);
