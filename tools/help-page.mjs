// The frame around the offline help: contents on the left, the topic in the
// middle and the headings of the topic on the right.
export const template=({version,side,body})=>`<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>VisualC Documentation</title>
<style>
:root{--paper:#fff;--side:#f5f7fa;--ink:#1b2430;--soft:#5a6677;--line:#dde3ea;--accent:#1560d0;--tint:#e8f0fc;--code:#f6f8fb;--k:#7a2fb5;--s:#a2430d;--n:#a2430d;--c:#197737;--f:#00649c}
@media(prefers-color-scheme:dark){:root:not([data-theme=light]){--paper:#171b21;--side:#1e232b;--ink:#e6eaf0;--soft:#9aa6b6;--line:#303845;--accent:#7cc0ff;--tint:#22344b;--code:#11151b;--k:#c39bff;--s:#f3b27a;--n:#f3b27a;--c:#7fc592;--f:#62cfdc}}
:root[data-theme=dark]{--paper:#171b21;--side:#1e232b;--ink:#e6eaf0;--soft:#9aa6b6;--line:#303845;--accent:#7cc0ff;--tint:#22344b;--code:#11151b;--k:#c39bff;--s:#f3b27a;--n:#f3b27a;--c:#7fc592;--f:#62cfdc}
html{color-scheme:light dark}:root[data-theme=dark]{color-scheme:dark}:root[data-theme=light]{color-scheme:light}td:first-child code{overflow-wrap:normal}
*{box-sizing:border-box}html{scroll-padding-top:72px}
body{margin:0;background:var(--paper);color:var(--ink);font:16px/1.6 "Segoe UI Variable Text","Segoe UI",system-ui,sans-serif}
a{color:var(--accent);text-decoration:none}a:hover{text-decoration:underline}
:focus-visible{outline:2px solid var(--accent);outline-offset:2px;border-radius:3px}
header{position:fixed;inset:0 0 auto 0;height:56px;display:flex;align-items:center;gap:16px;padding:0 20px;background:var(--side);border-bottom:1px solid var(--line);z-index:3}
header b{font-size:17px;white-space:nowrap}header span{color:var(--soft);font-size:14px;white-space:nowrap}
header input{margin-left:auto;width:min(380px,45vw);padding:8px 12px;font:inherit;font-size:15px;color:inherit;background:var(--paper);border:1px solid var(--line);border-radius:6px}
header button{font:inherit;font-size:14px;color:inherit;background:none;border:1px solid var(--line);border-radius:6px;padding:7px 12px;cursor:pointer;white-space:nowrap}
#menu{display:none}
#side{position:fixed;inset:56px auto 0 0;width:290px;overflow:auto;padding:12px 10px 40px;background:var(--side);border-right:1px solid var(--line);font-size:14.5px}
#side h2{font-size:14px;margin:20px 10px 4px;color:var(--soft);font-weight:600}
#side ul{list-style:none;margin:0;padding:0}#side ul ul{padding-left:16px}
#side a,#side summary{display:block;padding:4px 10px;border-radius:5px;color:inherit;cursor:pointer;overflow-wrap:anywhere}
#side a:hover,#side summary:hover{background:var(--tint);text-decoration:none}
#side a.here{background:var(--tint);color:var(--accent);font-weight:600}
#side summary{list-style:none}#side summary::before{content:"";display:inline-block;width:6px;height:6px;margin:0 9px 2px 1px;border:solid var(--soft);border-width:0 1.5px 1.5px 0;transform:rotate(-45deg);transition:transform .12s}
#side details[open]>summary::before{transform:rotate(45deg)}
main{margin:56px 0 0 290px;padding:28px 48px 90px;display:grid;grid-template-columns:minmax(0,860px) 210px;gap:48px}
article{display:none}article.open{display:block}
#inside{position:sticky;top:84px;align-self:start;font-size:14px;max-height:calc(100vh - 110px);overflow:auto}
#inside p{margin:0 0 6px;font-weight:600}#inside a{display:block;color:var(--soft);padding:3px 0 3px 12px;border-left:2px solid var(--line)}#inside a:hover{color:var(--accent)}
.crumbs{color:var(--soft);font-size:14px;margin-bottom:10px}.crumbs strong{font-weight:400}
h1{font-size:34px;line-height:1.2;margin:0 0 16px;font-weight:650;text-wrap:balance}h2{font-size:23px;margin:38px 0 12px;padding-top:2px;font-weight:650}h3{font-size:18px;margin:28px 0 8px}
h2+p,h3+p{margin-top:0}
img{max-width:100%;height:auto;border:1px solid var(--line);border-radius:8px;display:block;margin:18px 0}
.table{overflow-x:auto;margin:14px 0}table{border-collapse:collapse;width:100%;font-size:15px}th{text-align:left;font-weight:600;background:var(--side)}th,td{padding:8px 12px;border-bottom:1px solid var(--line);vertical-align:top}
code{font:0.9em Consolas,"Cascadia Mono",monospace;background:var(--code);border:1px solid var(--line);border-radius:4px;padding:1px 5px;overflow-wrap:anywhere}
.code{position:relative;margin:14px 0}.code pre{margin:0;padding:14px 16px;overflow-x:auto;background:var(--code);border:1px solid var(--line);border-radius:8px;font:14.5px/1.55 Consolas,"Cascadia Mono",monospace}
.code button{position:absolute;right:8px;top:8px;font:13px "Segoe UI",sans-serif;color:var(--soft);background:var(--paper);border:1px solid var(--line);border-radius:5px;padding:3px 9px;cursor:pointer;opacity:0}.code:hover button,.code button:focus{opacity:1}
pre i{font-style:normal}.k,.d{color:var(--k)}.s{color:var(--s)}.n{color:var(--n)}.c{color:var(--c)}.f{color:var(--f)}
aside{margin:16px 0;padding:12px 16px;background:var(--tint);border-radius:8px}
hr{border:0;border-top:1px solid var(--line);margin:36px 0 14px}
#found{display:none}#found.open{display:block}#found a{display:block;padding:10px 12px;border-bottom:1px solid var(--line);color:inherit}#found a b{color:var(--accent);font-weight:600}#found a span{display:block;color:var(--soft);font-size:14.5px}#found a:hover{background:var(--tint);text-decoration:none}
@media(max-width:1180px){main{grid-template-columns:minmax(0,1fr)}#inside{display:none}}
@media(max-width:800px){#menu{display:block}header span{display:none}#side{transform:translateX(-100%);transition:transform .15s;z-index:2}#side.open{transform:none}main{margin-left:0;padding:22px 18px 60px}header input{width:100%;min-width:0}}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
@media print{header,#side,#inside{display:none}main{margin:0;padding:0;display:block}}
</style></head><body>
<header><button id="menu" type="button">Contents</button><b>VisualC</b><span>Documentation for version ${version}</span><input id="find" type="search" placeholder="Search" aria-label="Search the documentation"><button id="theme" type="button">Theme</button></header>
<nav id="side" aria-label="Contents">${side}</nav>
<main><div id="page"><section id="found" aria-live="polite"></section>
${body}
</div><nav id="inside" aria-label="In this article"></nav></main>
<script>
(function(){
var side=document.getElementById('side'),found=document.getElementById('found'),find=document.getElementById('find'),inside=document.getElementById('inside');
var pages=[].slice.call(document.querySelectorAll('article')),links=[].slice.call(side.querySelectorAll('a'));
function make(tag,text){var e=document.createElement(tag);e.textContent=text;return e;}
function show(){
  var hash='';try{hash=decodeURIComponent(location.hash.slice(1));}catch(e){}
  var id=hash.split('~')[0]||'home',page=document.getElementById(id);
  if(!page||page.tagName!=='ARTICLE'){id='home';page=document.getElementById(id);}
  found.className='';pages.forEach(function(p){p.className=p===page?'open':'';});
  links.forEach(function(a){var here=a.getAttribute('href')==='#'+id;a.className=here?'here':'';
    if(here){a.setAttribute('aria-current','page');for(var d=a.parentNode;d!==side;d=d.parentNode)if(d.tagName==='DETAILS')d.open=true;
      var r=a.getBoundingClientRect();if(r.top<70||r.bottom>innerHeight)side.scrollTop+=r.top-innerHeight/2;}
    else a.removeAttribute('aria-current');});
  document.title=page.querySelector('h1').textContent+' - VisualC';
  inside.textContent='';var heads=[].slice.call(page.querySelectorAll('h2'));
  if(heads.length>1){inside.appendChild(make('p','In this article'));heads.forEach(function(h){var a=make('a',h.textContent);a.href='#'+h.id;inside.appendChild(a);});}
  var at=hash.indexOf('~')>0&&document.getElementById(hash);if(at)at.scrollIntoView();else scrollTo(0,0);
  side.className='';
}
function search(){
  var q=find.value.trim().toLowerCase();if(!q){show();return;}
  var hits=[];pages.forEach(function(p){
    var title=p.querySelector('h1').textContent,low=title.toLowerCase(),text=p.textContent.toLowerCase(),score=low===q?0:low.indexOf(q)===0?1:low.indexOf(q)>0?2:text.indexOf(q)>=0?3:-1;
    if(score>=0)hits.push({p:p,title:title,score:score});});
  hits.sort(function(a,b){return a.score-b.score||a.title.length-b.title.length;});
  pages.forEach(function(p){p.className='';});inside.textContent='';found.textContent='';found.className='open';
  found.appendChild(make('h1',hits.length?'Results for “'+find.value.trim()+'”':'Nothing found for “'+find.value.trim()+'”'));
  if(!hits.length)found.appendChild(make('p','Try a shorter word, or the name of a function or control.'));
  hits.slice(0,60).forEach(function(h){var a=document.createElement('a'),first=h.p.querySelector('h1~p');a.href='#'+h.p.id;a.appendChild(make('b',h.title));if(first)a.appendChild(make('span',first.textContent));
    a.onclick=function(){find.value='';if(location.hash===a.getAttribute('href'))show();};found.appendChild(a);});
  scrollTo(0,0);
}
find.oninput=search;
find.onkeydown=function(e){var a=found.querySelector('a');if(e.key==='Enter'&&a)a.click();if(e.key==='Escape'){find.value='';show();}};
document.getElementById('menu').onclick=function(){side.className=side.className?'':'open';};
var root=document.documentElement;try{var t=localStorage.getItem('theme');if(t)root.setAttribute('data-theme',t);}catch(e){}
document.getElementById('theme').onclick=function(){var dark=root.getAttribute('data-theme')?root.getAttribute('data-theme')==='dark':matchMedia('(prefers-color-scheme:dark)').matches,next=dark?'light':'dark';root.setAttribute('data-theme',next);try{localStorage.setItem('theme',next);}catch(e){}};
document.addEventListener('click',function(e){var b=e.target;if(b.parentNode&&b.parentNode.className==='code'&&b.tagName==='BUTTON'){var t=b.nextSibling.textContent,done=function(){b.textContent='Copied';setTimeout(function(){b.textContent='Copy';},1500);};
  if(navigator.clipboard)navigator.clipboard.writeText(t).then(done,function(){});}});
addEventListener('hashchange',show);show();
})();
</script></body></html>
`;
