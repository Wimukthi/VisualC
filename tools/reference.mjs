// Development only. Writes the reference pages and the offline help from the
// same lines the IDE shows, so neither can drift from the program.
//   node tools/reference.mjs           writes docs/reference, parts of the guide and docs/help.html
//   node tools/reference.mjs --check   fails when a page is stale or a link is broken
import fs from 'node:fs';
import path from 'node:path';
import {template} from './help-page.mjs';
const read=file=>fs.readFileSync(file,'utf8').replaceAll('\r','');
const matches=(file,re)=>[...read(file).matchAll(re)];
const version=read('version.h').match(/#define VC_VERSION "([^"]+)"/)[1];

// One macro call per line: NAME(word,number,"text",...) with C escapes.
function calls(file,name) {
    return read(file).split('\n').filter(l=>l.startsWith(name+'(')).map(line=>{
        const out=[]; let i=name.length+1,now='',text=false;
        for(;i<line.length;i++) {
            const c=line[i];
            if(text) {
                if(c==='\\') { const e=line[++i]; now+=e==='n'?'\n':e==='t'?'\t':e; }
                else if(c==='"') text=false; else now+=c;
            } else if(c==='"') text=true;
            else if(c===',' || c===')') { out.push(now.trim()===now?now:now); now=''; if(c===')') break; }
            else now+=c;
        }
        return out;
    });
}
const cell=s=>String(s).replaceAll('|','\\|').replaceAll('<','&lt;').replace(/\n/g,' ');
const table=(head,rows)=>'| '+head.join(' | ')+' |\n|'+head.map(()=>'---').join('|')+'|\n'+rows.map(r=>'| '+r.join(' | ')+' |').join('\n')+'\n';
const code=s=>'```c\n'+s+'\n```\n';
const slug=s=>s.toLowerCase().replace(/[^\w\- ]/g,'').replaceAll(' ','-');
const pages=new Map();      // file below docs/ -> markdown

// ---- functions
const functions=calls('functions.def','FUNCTION').map(([name,group,syntax,params,returns,help,example,see])=>({name,group,syntax,params,returns,help,example,see:see.split(/[ ,]+/).filter(Boolean)}));
const byName=new Map(functions.map(f=>[f.name,f]));
const groups=[...new Set(functions.map(f=>f.group))];
const groupHelp={
    'Messages':'Show a message, ask a question or let people choose a file.','Text':'Join, cut, search and change texts.','Numbers':'Calculate, round and turn text into numbers.',
    'Dates and times':'Read the clock and calculate with dates.','Files and folders':'Read, write, copy and find files.','Programs and settings':'Start programs, remember settings and ask Windows.',
    'Working with controls':'Read and change the controls on a form.','Drawing and games':'Draw on a PictureBox and ask for the mouse and the keys.','Lists':'Fill list boxes and read the choice.','Forms':'Open, close and control windows.','Database':'Work with the records of a Data control.','ActiveX':'Talk to components made by others.'};
for(const g of groups) if(!groupHelp[g]) throw Error('Describe the group '+g);
const fn=name=>{ if(!byName.has(name)) throw Error('Unknown function '+name); return 'functions/'+name.toLowerCase()+'.md'; };
const first=s=>s.match(/^.*?[.?!](?= |$)/s)?.[0]||s;
functions.forEach((f,i)=>{
    const own=f.name.startsWith('ui_'),before=functions[i-1],after=functions[i+1];
    let t=`[Documentation](../../README.md) › [Reference](../../reference.md) › [${f.group}](../../reference.md#${slug(f.group)}) › **${f.name}**\n\n# ${f.name}\n\n${f.help}\n\n## Syntax\n\n${code(f.syntax)}\n`;
    if(f.params) t+='## Parameters\n\n'+table(['Name','Meaning'],f.params.split('|').map(p=>{ const k=p.indexOf(':'); return ['`'+p.slice(0,k).trim()+'`',cell(p.slice(k+1).trim())]; }))+'\n';
    t+='## Return value\n\n'+(f.returns||'None.')+'\n\n## Example\n\n'+code(f.example)+'\n## Requirements\n\n';
    t+=own?'Available in every form. Other source files need `#include "ui.h"`.\n':'Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.\n';
    if(f.see.length) t+='\n## See also\n\n'+f.see.map(s=>`[${s}](${path.posix.basename(fn(s))})`).join(' · ')+'\n';
    t+='\n---\n\n'+[before&&`← [${before.name}](${before.name.toLowerCase()}.md)`,after&&`[${after.name}](${after.name.toLowerCase()}.md) →`].filter(Boolean).join(' · ')+'\n';
    pages.set('reference/'+fn(f.name),t);
});

// ---- controls and properties
const tools=matches('ide/Main.c',/\{L"([^"]+)",L"([^"]+)",L"[^"]*",L"([^"]+)",(\d+),(\d+)\}/g).map(([,type,base,event,w,h])=>({type,base,event,w,h}));
const kinds=new Map(calls('properties.def','CONTROL').map(([type,caption,captionHelp,eventHelp,help])=>[type,{caption,captionHelp,eventHelp,help}]));
const basic=calls('properties.def','BASIC'),rows=calls('properties.def','ROW'),formRows=calls('properties.def','FORM_ROW');
const fits=(list,type)=>list==='*' || (list.startsWith('~')?!list.slice(1).split(' ').includes(type):list.split(' ').includes(type));
const shown=t=>t==='Edit'?'Multiline':t;
const text='ui_text ui_read TextOf',list='ui_add ui_clear ui_index ui_select ui_item ItemOf';
const extra={
    Button:['ui_text ui_enable ui_focus','ui_text(form->button1, L"Please wait");\nui_enable(form->button1, 0);'],
    Label:['ui_text ui_set_number ui_color ui_back','ui_text(form->label1, L"Saved");\nui_color(form->label1, 0x197737);'],
    TextBox:[text+' ui_focus','if (!Len(Trim(TextOf(form->text1)))) {\n    MsgBox(L"Please enter a name.", vcExclamation);\n    ui_focus(form->text1);\n}'],
    CheckBox:['ui_checked ui_check','if (ui_checked(form->check1)) ui_text(form->label1, L"With breakfast");'],
    Radio:['ui_checked ui_check','String size = ui_checked(form->radio1) ? L"Small" : L"Large";\nui_text(form->label1, size);'],
    ComboBox:[list,'ui_add(form->combo1, L"Orange");\nui_select(form->combo1, 0);'],
    ListBox:[list+' ui_selected','int choice = ui_index(form->list1);\nif (choice >= 0) ui_text(form->label1, ItemOf(form->list1, choice));'],
    Edit:[text,'ui_text(form->memo1, ReadText(L"notes.txt"));'],
    Frame:['ui_text ui_visible','ui_text(form->frame1, L"Delivery address");'],
    PictureBox:['ui_picture ui_draw_clear ui_draw_line ui_draw_circle ui_draw_box ui_draw_text','ui_picture(form->picture1, L"photo.jpg");\nui_draw_circle(form->picture1, 60, 60, 24, 0xFFD040);'], Image:['ui_picture','ui_picture(form->image1, L"logo.png");'],
    HScrollBar:['ui_value ui_position','ui_set_number(form->label1, ui_value(form->hscroll1));'], VScrollBar:['ui_value ui_position','ui_set_number(form->label1, ui_value(form->vscroll1));'],
    Timer:['ui_enable Now Format','void timer1_tick(Main *form)\n{\n    ui_text(form->label1, Format(Now(), L"hh:nn:ss"));\n}'],
    DriveListBox:['ui_index ItemOf ui_directory','ui_directory(form->directory1, ItemOf(form->drive1, ui_index(form->drive1)), 1);'],
    DirListBox:['ui_directory ui_index ItemOf','ui_directory(form->directory1, L"C:\\\\Users", 1);'],
    FileListBox:['ui_directory ui_index ItemOf','ui_directory(form->files1, L"*.txt", 0);'],
    Shape:['ui_back ui_color ui_visible','ui_back(form->shape1, 0x197737);'], Line:['ui_color ui_visible','ui_color(form->line1, 0xC02030);'],
    Data:['ui_db_new ui_db_save ui_db_delete ui_db_move ui_db_error','if (!ui_db_save(form->data1)) MsgBox(ui_db_error(form->data1), vcExclamation);'],
    OLE:['ui_text ui_read','ui_text(form->ole1, L"Paste a picture here");'],
    TabControl:['ui_index ui_select ui_count ui_add','ui_select(form->tabs1, 1);'],
    ProgressBar:['ui_position ui_value ui_range','for (int i = 0; i <= 100; i++) {\n    ui_position(form->progress1, i);\n    Pause(0.02);\n}'],
    Slider:['ui_value ui_position ui_range','ui_set_int(form->label1, ui_value(form->slider1));'],
    NumberBox:['ui_value ui_position ui_range','int total = ui_value(form->number1) * 12;\nui_set_int(form->label1, total);'],
    DatePicker:['ui_date ui_set_date Format DateAdd','ui_text(form->label1, Format(ui_date(form->date1), L"dddd"));'],
    Calendar:['ui_date ui_set_date Format DateDiff','ui_text(form->label1, Format(ui_date(form->calendar1), L"d mmmm yyyy"));'],
    ListView:['ui_add ui_set_cell CellOf ui_index ui_remove ui_clear ui_count','int row = ui_add(form->listview1, L"Ann;31");\nui_set_cell(form->listview1, row, 1, L"32");'],
    TreeView:['ui_add ui_add_child ui_expand ui_index ItemOf ui_remove ui_clear','int fruit = ui_add(form->tree1, L"Fruit");\nui_add_child(form->tree1, fruit, L"Apple");\nui_expand(form->tree1, fruit, 1);'],
    RichTextBox:['ui_rich_format ui_rich_load ui_rich_save ui_text TextOf','ui_rich_format(form->rich1, L"bold");'],
    LinkLabel:['ui_text ui_color Launch','Launch(L"https://www.wikipedia.org");'],
    StatusBar:['ui_set_cell ui_text ui_index','ui_set_cell(form->statusbar1, 0, 0, L"Saved");'],
    ActiveX:['ui_ax_set ui_ax_get ui_ax_call ui_ax_event','ui_ax_set(form->activex1, L"Silent", L"1");']
};
const choices=s=>s?' Choices: '+s.split('|').join(', ')+'.':'';
const propertyLink=label=>`[${label}](../properties.md#${slug(label)})`;
const pictured=new Set(tools.map(t=>t.type).filter(t=>!['Timer','ActiveX'].includes(t)));
tools.forEach((t,i)=>{
    const k=kinds.get(t.type),name=shown(t.type),mine=rows.filter(r=>fits(r[4],t.type));
    if(!k || !extra[t.type]) throw Error('Describe the control '+t.type);
    let s=`[Documentation](../../README.md) › [Reference](../../reference.md) › [Controls](../../reference.md#controls) › **${name}**\n\n# ${name}\n\n${k.help}\n\n`;
    if(pictured.has(t.type)) s+=`![${name} in a running program](../../images/control-${t.type.toLowerCase()}.png)\n\n`;
    s+='## Example\n\n'+code(extra[t.type][1])+'\n## Properties\n\n';
    s+=table(['Property','Description'],[...basic.filter(b=>!['Event','Text'].includes(b[0]) && (b[0]!=='Binding' || ['Label','TextBox','CheckBox','Edit'].includes(t.type))).slice(0,1),[k.caption,k.captionHelp],...basic.slice(2).filter(b=>b[0]!=='Event' && (b[0]!=='Binding' || ['Label','TextBox','CheckBox','Edit'].includes(t.type))),
        ...mine.filter(r=>r[1]!=='EVENT').map(r=>[r[0],r[6]+choices(r[5])])].map(([a,b])=>[a===k.caption?'**'+a+'**':propertyLink(a),cell(b)]))+'\n';
    s+='## Events\n\n'+table(['Event','Function name','When it runs'],[...(t.type==='Frame'?[]:[[t.event[0].toUpperCase()+t.event.slice(1),'`'+t.base+'1_'+t.event+'`',cell(k.eventHelp)]]),
        ...mine.filter(r=>r[1]==='EVENT').map(r=>[r[0].replace('On ','').replace(/^./,c=>c.toUpperCase()).replace('Double','Double-click'),'`'+t.base+'1_'+r[0].slice(3)+'`',cell(r[6])])])+'\n';
    s+='## Useful functions\n\n'+extra[t.type][0].split(' ').map(f=>`- [${f}](../${fn(f)})  ${first(byName.get(f).help)}`).join('\n')+'\n';
    s+=`\n## Facts\n\nA new ${name} is ${t.w} × ${t.h} units large and is named \`${t.base}1\`, \`${t.base}2\` and so on.\n`;
    const a=tools[i-1],b=tools[i+1];
    s+='\n---\n\n'+[a&&`← [${shown(a.type)}](${a.type.toLowerCase()}.md)`,b&&`[${shown(b.type)}](${b.type.toLowerCase()}.md) →`].filter(Boolean).join(' · ')+'\n';
    pages.set('reference/controls/'+t.type.toLowerCase()+'.md',s);
});
{
    const who=l=>{ const on=tools.filter(t=>fits(l,t.type)); return on.length===tools.length?'every control':on.length>12?'every control except '+(tools.filter(t=>!fits(l,t.type)).map(t=>shown(t.type)).join(', ')):on.map(t=>`[${shown(t.type)}](controls/${t.type.toLowerCase()}.md)`).join(', '); };
    const value={CHECK:'Yes or No',UNCHECK:'Yes or No',NUMBER:'A number',TEXT:'Text',COLOR:'A color such as `#1A68D5`',FACE:'A font name',EVENT:'The name of a C function',FILE:'A picture file'};
    let s='[Documentation](../README.md) › [Reference](../reference.md) › **Properties**\n\n# Properties\n\nSelect a control and change these values in the Properties window. The same explanation appears there below the list.\n\n![The Properties window](../images/properties.png)\n\n';
    for(const [name,help] of basic) s+=`## ${name}\n\n${help}\n\n`;
    for(const [name,kind,,,l,c,help] of rows) s+=`## ${name}\n\n${help}\n\n- **Value**: ${kind==='CHOICE'?c.split('|').join(', '):value[kind]}\n- **Found on**: ${who(l)}\n\n`;
    s+='## Properties of the form\n\nClick an empty place on the form to see these.\n\n'+table(['Property','Description'],formRows.map(r=>['**'+r[0]+'**',cell(r[5])]));
    pages.set('reference/properties.md',s);
}

// ---- commands, from the designer files
const form=name=>read('ide/'+name+'.form').trimEnd().split('\n').slice(1).map(line=>{
    const [kind,name,x,y,,,flags,,...words]=line.split(' ');
    return {kind,name,x:+x,y:+y,command:flags.split(':')[1],text:words.join(' ')};
});
const menu=form('MenuBar').sort((a,b)=>a.x-b.x);
const commands=new Map(calls('ide/commands.def','COMMAND').map(([key,,label,shortcut,help])=>[key,{text:label,shortcut,help}]));
// Numbered designer files register themselves just as they do in generate.c.
const custom=fs.readdirSync('ide').sort((a,b)=>a.localeCompare(b,'en',{numeric:true})).flatMap(file=>{
    const m=/^(Custom(\d{2,})(Pane|Menu|Bar|Command))\.form$/.exec(file);
    if(!m) return [];
    const label=read('ide/'+file).split('|',1)[0];
    if(m[3]!=='Menu') commands.set('custom'+m[2],{text:label,shortcut:'',help:''});
    return [{file:m[1],kind:m[3],text:label}];
});
for(const row of custom) if(row.kind==='Menu') menu.push(row);
const builtins=new Map();
for(const file of fs.readdirSync('ide').filter(f=>f.endsWith('.form')&&!f.startsWith('Custom'))) {
    const role=read('ide/'+file).split('\n')[0].match(/ @menu \d+ (\w+)/);
    if(role) builtins.set(role[1],file.slice(0,-5));
}
if(tools.length<33 || menu.length<11 || functions.length<140) throw Error('Review changed reference declarations');
{
    let s='[Documentation](../README.md) › [Reference](../reference.md) › **Menus and shortcuts**\n\n# Menus and shortcuts\n\nEvery command of VisualC. Rest the pointer on a toolbar button to read the same description in the program.\n\n';
    for(const heading of menu) {
        const file=heading.file || builtins.get(heading.name);
        s+='## '+heading.text+'\n\n'+table(['Command','Shortcut','What it does'],form(file).sort((a,b)=>a.y-b.y).filter(r=>r.kind!=='Label').map(r=>{
            const action=commands.get(r.command); if(!action) throw Error('Unknown action in '+file+' '+r.command);
            return ['**'+cell(r.text||action.text)+'**',action.shortcut?'`'+action.shortcut+'`':'',cell(action.help)];
        }))+'\n';
    }
    s+='## More keys\n\n'+table(['Key','What it does'],[['`F7`','Changes between the form and its code'],['`Ctrl+Page Up`, `Ctrl+Page Down`','Previous or next form'],['`Ctrl+Tab`','Next tab'],['Arrow keys','Move the selected controls by one unit'],['`Shift`+arrow','Resizes the selected controls'],['`Alt` while dragging','Ignores the grid']].filter(r=>r[0]!=='`Ctrl+Tab`'));
    if(custom.length) s+='\n## Designer additions\n\n'+table(['Type','Title','Source'],custom.map(c=>[c.kind,cell(c.text),`[${c.file}](../../ide/${c.file}.form)`]));
    pages.set('reference/commands.md',s);
}

// ---- constants of vc.h
{
    const all=matches('vc.h',/\b(vc[A-Z]\w+)\b/g).map(m=>m[1]),known=[...new Set(all)];
    pages.set('reference/constants.md','[Documentation](../README.md) › [Reference](../reference.md) › **Constants**\n\n# Constants\n\nNames with a fixed meaning. They need `#include "vc.h"`.\n\n'+[
        ['Buttons of a message box','Add one of these to [MsgBox](functions/msgbox.md).',[['vcOKOnly','OK'],['vcOKCancel','OK and Cancel'],['vcYesNo','Yes and No'],['vcYesNoCancel','Yes, No and Cancel'],['vcRetryCancel','Retry and Cancel'],['vcAbortRetryIgnore','Abort, Retry and Ignore'],['vcDefaultButton2','Enter presses the second button'],['vcDefaultButton3','Enter presses the third button']]],
        ['Icons of a message box','Add one of these with a plus sign.',[['vcInformation','Something worth knowing'],['vcQuestion','A question'],['vcExclamation','A warning'],['vcCritical','An error']]],
        ['Answers of a message box','What MsgBox returns.',[['vcOK','OK'],['vcCancel','Cancel or Esc'],['vcYes','Yes'],['vcNo','No'],['vcRetry','Retry'],['vcAbort','Abort'],['vcIgnore','Ignore']]],
        ['Text','Characters that are hard to type.',[['vcCrLf','Starts a new line'],['vcTab','A tab'],['vcNullString','An empty text']]],
        ['Letters','For [StrConv](functions/strconv.md) and comparisons.',[['vcUpperCase','ALL CAPITALS'],['vcLowerCase','small letters'],['vcProperCase','Every Word Starts With A Capital'],['vcTextCompare','Ignores the difference between A and a'],['vcBinaryCompare','A and a are different']]],
        ['Days of the week','What [Weekday](functions/weekday.md) returns.',['Sunday','Monday','Tuesday','Wednesday','Thursday','Friday','Saturday'].map(d=>['vc'+d,d])]
    ].map(([h,p,l])=>[h,p,l.filter(([n])=>known.includes(n))]).filter(x=>x[2].length).map(([h,p,l])=>`## ${h}\n\n${p}\n\n`+table(['Name','Meaning'],l.map(([n,m])=>['`'+n+'`',m]))).join('\n'));
}

// ---- reference home
{
    const api=matches('build.c',/(?:const wchar_t \*|void \*|void |long |int )(ui_\w+)\([^)]*\);/g);
    const missing=api.map(m=>m[1]).filter(n=>!byName.has(n));
    if(missing.length) throw Error('Describe '+missing.join(', ')+' in functions.def');
    let s=`[Documentation](README.md) › **Reference**\n\n# Reference\n\nVisualC ${version} has ${tools.length} controls and ${functions.length} built-in functions. Each has a page with its syntax, its parameters and an example.\n\n`;
    s+='- [Controls](#controls)\n- [Properties](reference/properties.md)\n'+groups.map(g=>`- [${g}](#${slug(g)})  ${groupHelp[g]}`).join('\n')+'\n- [Constants](reference/constants.md)\n- [Menus and shortcuts](reference/commands.md)\n\n';
    s+='## Controls\n\n![Every visible control in a running program](images/gallery.png)\n\n![The newer controls](images/gallery2.png)\n\n'+table(['Control','Description','Main event'],tools.map(t=>[`[${shown(t.type)}](reference/controls/${t.type.toLowerCase()}.md)`,cell(kinds.get(t.type).help),t.type==='Frame'?'':t.event[0].toUpperCase()+t.event.slice(1)]))+'\n';
    for(const g of groups) s+=`## ${g}\n\n${groupHelp[g]}\n\n`+table(['Function','Description'],functions.filter(f=>f.group===g).map(f=>[`[${f.name}](reference/${fn(f.name)})`,cell(first(f.help))]))+'\n';
    pages.set('reference.md',s.trimEnd()+'\n');
}

// ---- errors
pages.set('errors.md','[Documentation](README.md) › **Errors explained**\n\n# Errors explained\n\nA C compiler is precise but short. VisualC adds these explanations below the message, in the tip over the marked place and in the list of problems. Turn them off under [Settings](settings.md#errors-and-help).\n\n![A mistake with its explanation](images/quickfix.png)\n\nThe first problem is the one to repair. Those after it are often its consequences.\n\n'+
    table(['The message contains','What to do'],calls('ide/errors.def','EXPLAIN').map(([a,b])=>['`'+a.replaceAll('|','\\|')+'`',cell(b)])));

// ---- settings, between two markers of a written page
function between(file,mark,content) {
    const old=read('docs/'+file),a=`<!-- ${mark} -->`,b=`<!-- /${mark} -->`,i=old.indexOf(a),j=old.indexOf(b);
    if(i<0 || j<i) throw Error(file+' needs the markers '+a+' and '+b);
    pages.set(file,old.slice(0,i+a.length)+'\n'+content+old.slice(j));
}
{
    const picture={'General':'options','Code editor':'options-editor','Colors':'options-colors','Errors and help':'options-errors','Form designer':'options-designer','Projects':'options-projects'};
    let s='',open=[];
    const flush=()=>{ if(open.length) s+=table(['Setting','Starts as','Effect'],open)+'\n'; open=[]; };
    for(const line of read('ide/options.def').split('\n')) {
        const kind=line.match(/^(PAGE|SWITCH|PICK|AMOUNT)\(/)?.[1]; if(!kind) continue;
        fs.mkdirSync('build',{recursive:true});
        const a=callsIn(line,kind);
        if(kind==='PAGE') {
            flush(); s+=`\n### ${a[0]}\n\n${a[1]}.\n\n![The ${a[0]} page of Settings](images/${picture[a[0]]}.png)\n\n`;
            if(a[0]==='Code editor') open.push(['**Font**','Consolas','The typeface of the code. Only fonts with equally wide letters are listed.']);
            if(a[0]==='Colors') open.push(['**Color scheme**','Follow the theme','One of '+calls('ide/schemes.def','SCHEME').length+' ready-made schemes: '+calls('ide/schemes.def','SCHEME').map(x=>x[0]).join(', ')+'.'],['**My own colors**','','Click any of the eight colors to change it. The sample shows the result.']);
        } else if(kind==='SWITCH') open.push(['**'+a[2]+'**',a[1]==='1'?'On':'Off',cell(a[3])]);
        else if(kind==='PICK') open.push(['**'+a[3]+'**',a[2].split('|')[+a[1]],cell(a[4])+' Choices: '+a[2].split('|').join(', ')+'.']);
        else open.push(['**'+a[5]+'**',a[1]+' '+a[4],cell(a[6])+` From ${a[2]} to ${a[3]}.`]);
    }
    flush(); between('settings.md','settings',s);
}
between('memory.md','safety','\n'+table(['VisualC says','Why, and what to do'],[...new Map(calls('ide/safety.def','SAFETY').map(a=>[a[3].replace(' in line {line}',' earlier').replace(/^\{name\}/,'The variable').replace('{name}','the array'),cell(a[4])]))]) +'\n');
function callsIn(line,name) { const t='build/.line.def'; fs.writeFileSync(t,line); const r=calls(t,name)[0]; fs.rmSync(t); return r; }

// ---- contents tree. The same tree drives the guide and the offline help.
const tree=[
    ['Get started',[['learn-c.md','Learn C'],['getting-started.md','Your first program'],['tutorial-booking.md','Tutorial: a booking form'],['installation.md','Install VisualC']]],
    ['Build programs',[['designer.md','Design a form'],['code-editor.md','Write code'],['memory.md','Memory mistakes'],['debugging.md','Find bugs with the debugger'],['project-types.md','Types of projects'],['projects.md','Menus, pictures, events and files'],['data.md','Databases and ActiveX'],['settings.md','Settings and project properties']]],
    ['Reference',[['reference.md','Overview'],
        ['','Controls',tools.map(t=>['reference/controls/'+t.type.toLowerCase()+'.md',shown(t.type)])],
        ...groups.map(g=>['',g,functions.filter(f=>f.group===g).map(f=>['reference/'+fn(f.name),f.name])]),
        ['reference/properties.md','Properties'],['reference/constants.md','Constants'],['reference/commands.md','Menus and shortcuts'],['errors.md','Errors explained']]],
    ['Change VisualC itself',[['designing-visualc.md','Design the IDE with itself'],['development.md','Build from source']]]
];
between('README.md','contents',tree.map(([title,items])=>`\n### ${title}\n\n`+items.map(([file,name,children])=>children?`- **${name}**: `+children.map(([f,n])=>`[${n}](${f})`).join(', '):`- [${name}](${file})`).join('\n')+'\n').join(''));

// ---- offline help
const pageText=file=>pages.get(file)??read('docs/'+file);
const pageId=file=>file==='README.md'?'home':file.replace(/^reference\//,'').replace(/\.md$/,'');
const esc=s=>s.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');
const known=new Set(['README.md']);
(function walk(items) { for(const [file,,children] of items) { if(children) walk(children); if(file) known.add(file); } })(tree.flatMap(t=>t[1]));
function target(dest,file) {
    if(/^https?:/.test(dest)) return dest;
    const [to,anchor]=dest.split('#'),full=to?path.posix.normalize(path.posix.join(path.posix.dirname(file),to)):file;
    if(known.has(full)) return '#'+pageId(full)+(anchor?'~'+anchor:'');
    return 'https://github.com/Wimukthi/VisualC/blob/main/'+path.posix.normalize(path.posix.join('docs',full));
}
function inline(s,file) {
    const kept=[]; const keep=h=>{ kept.push(h); return '\u0001'+(kept.length-1)+'\u0002'; };
    s=s.replace(/`([^`]+)`/g,(_,c)=>keep('<code>'+esc(c.replaceAll('\\|','|'))+'</code>'));
    s=s.replaceAll('\\|','|').replaceAll('&lt;','<'); s=esc(s);
    s=s.replace(/!\[([^\]]*)\]\(([^)]+)\)/g,(_,alt,src)=>keep(`<img loading="lazy" alt="${alt.replaceAll('"','&quot;')}" src="${path.posix.normalize(path.posix.join(path.posix.dirname(file),src))}">`));
    s=s.replace(/\[([^\]]+)\]\(([^)]+)\)/g,(_,label,dest)=>{ const t=target(dest,file); return `<a href="${t}"${t[0]==='#'?'':' target="_blank" rel="noopener"'}>${label}</a>`; });
    s=s.replace(/\*\*([^*]+)\*\*/g,'<strong>$1</strong>');
    for(let n=0;n<3;n++) s=s.replace(/\u0001(\d+)\u0002/g,(_,i)=>kept[i]);
    return s;
}
function paint(s) {
    return esc(s).replace(/(\/\*[\s\S]*?\*\/)|(L?"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)')|(^#\w+)|\b(if|else|for|while|do|switch|case|break|continue|return|static|const|struct|typedef|void|int|long|double|char|wchar_t|unsigned|String|Date|Main|HWND|sizeof)\b|\b(\d[\w.]*)\b|\b([A-Za-z_]\w*)(?=\()/gm,
        (all,comment,string,hash,word,number,call)=>`<i class="${comment?'c':string?'s':hash?'d':word?'k':number?'n':'f'}">${all}</i>`);
}
function html(md,file) {
    const L=md.replace(/<!--.*?-->/gs,'').split('\n'); let out='',i=0;
    while(i<L.length) {
        const l=L[i]; let m;
        if(!l.trim()) { i++; continue; }
        if((m=/^```(\w*)/.exec(l))) { const body=[]; while(++i<L.length && !L[i].startsWith('```')) body.push(L[i]); i++; const t=body.join('\n'); out+=`<div class="code"><button type="button">Copy</button><pre>${m[1]==='c'?paint(t):esc(t)}</pre></div>`; continue; }
        if((m=/^(#+) (.*)/.exec(l))) { const id=pageId(file)+'~'+slug(m[2].replace(/[`*]/g,'')); out+=`<h${m[1].length} id="${id}">${inline(m[2],file)}</h${m[1].length}>`; i++; continue; }
        if(/^---+$/.test(l)) { out+='<hr>'; i++; continue; }
        if(l.startsWith('|')) {
            const r=[]; while(i<L.length && L[i].startsWith('|')) r.push(L[i++]);
            const cut=x=>x.replace(/^\| ?| ?\|$/g,'').split(/(?<!\\)\|/).map(c=>inline(c.trim(),file));
            out+='<div class="table"><table><thead><tr>'+cut(r[0]).map(c=>`<th>${c}</th>`).join('')+'</tr></thead><tbody>'+r.slice(2).map(x=>'<tr>'+cut(x).map(c=>`<td>${c}</td>`).join('')+'</tr>').join('')+'</tbody></table></div>'; continue;
        }
        if(l.startsWith('>')) {
            const q=[]; while(i<L.length && L[i].startsWith('>')) q.push(L[i++].replace(/^> ?/,''));
            const kind=/^\[!(\w+)\]/.exec(q[0])?.[1]; if(kind) q.shift();
            out+=`<aside>${kind?'<strong>'+kind[0]+kind.slice(1).toLowerCase()+'</strong> ':''}${inline(q.join(' '),file)}</aside>`; continue;
        }
        if((m=/^(\d+)\. |^- /.exec(l))) {
            const tag=m[1]?'ol':'ul',start=m[1]; const item=tag==='ol'?/^\d+\. /:/^- /; out+=tag==='ol'?`<ol start="${start}">`:'<ul>';
            while(i<L.length && item.test(L[i])) { let t=L[i++].replace(item,''); while(i<L.length && /^ {2,}\S/.test(L[i])) t+=' '+L[i++].trim(); out+=`<li>${inline(t,file)}</li>`; }
            out+=`</${tag}>`; continue;
        }
        const p=[]; while(i<L.length && L[i].trim() && !/^(#|```|\||>|- |\d+\. |---)/.test(L[i])) p.push(L[i++]);
        if(!p.length) p.push(L[i++]);
        const t=p.join(' '); out+=/ › /.test(t) && t.startsWith('[')?`<nav class="crumbs">${inline(t,file)}</nav>`:`<p>${inline(t,file)}</p>`;
    }
    return out;
}
{
    const ordered=[...known];
    const branch=items=>'<ul>'+items.map(([file,name,children])=>children?`<li><details><summary>${esc(name)}</summary>${branch(children)}</details></li>`:`<li><a href="#${pageId(file)}">${esc(name)}</a></li>`).join('')+'</ul>';
    const side=`<ul><li><a href="#home">Home</a></li></ul>`+tree.map(([title,items])=>`<h2>${esc(title)}</h2>`+branch(items)).join('');
    const body=ordered.map(f=>`<article id="${pageId(f)}">${html(pageText(f),f)}</article>`).join('\n');
    pages.set('help.html',template({version,side,body}));
}

// ---- write or check
const existing=['reference/functions','reference/controls'].flatMap(d=>fs.existsSync('docs/'+d)?fs.readdirSync('docs/'+d).map(f=>d+'/'+f):[]);
if(process.argv.includes('--check')) {
    for(const [file,content] of pages) if(!fs.existsSync('docs/'+file) || read('docs/'+file)!==content) throw Error('Stale docs/'+file+'. Run node tools/reference.mjs');
    for(const f of existing) if(!pages.has(f)) throw Error('Unknown page docs/'+f);
    const all=['README.md',...fs.readdirSync('docs',{recursive:true}).map(f=>'docs/'+String(f).replaceAll('\\','/')).filter(f=>f.endsWith('.md'))];
    const headings=new Map(all.map(f=>[f,new Set(matches(f,/^#+ (.*)$/gm).map(m=>slug(m[1].replace(/[`*]/g,''))))]));
    for(const file of all) for(const [,dest,anchor] of matches(file,/\]\(([^)# ]*)(?:#([^) ]+))?\)/g)) {
        if(dest.includes('://')) continue;
        const to=dest?path.posix.normalize(path.posix.join(path.posix.dirname(file),dest)):file;
        if(!fs.existsSync(to)) throw Error(file+' links to missing '+dest);
        if(anchor && headings.has(to) && !headings.get(to).has(anchor)) throw Error(file+' links to missing heading '+dest+'#'+anchor);
    }
    console.log(pages.size+' generated pages and all links are up to date.');
} else {
    for(const f of existing) if(!pages.has(f)) fs.rmSync('docs/'+f);
    for(const [file,content] of pages) { fs.mkdirSync(path.dirname('docs/'+file),{recursive:true}); fs.writeFileSync('docs/'+file,content); }
}
