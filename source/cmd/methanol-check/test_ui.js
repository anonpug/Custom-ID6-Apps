// Offline UI model checks. No diagnostic files or WebView runtime required.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const html = fs.readFileSync(__dirname+'/check.html','utf8');
const nodes = new Map();
function node() {
    return {selectedIndex:0, children:[], append(...args){this.children.push(...args)},
        add(value){this.children.push(value)},setAttribute(k,v){this[k]=v},
        replaceChildren(...args){this.children=args}};
}
for(const [,id] of html.matchAll(/ id="(\w+)"/g))nodes.set(id,node());
const get=id=>nodes.get(id);
const entry={Stamp:'Selected folder',Firmware:'NBTevo_A00000A',Frameworks:'Matched',
    Transactions:'Backup entry found',Lock:'Present',Presence:'Not listed'};
let response={Captures:[entry],Project:true,Binaries:3,Resources:4};
const context=vm.createContext({document:{createElement:node,getElementById:get},
    window:{scanLocal:()=>response},Option:function(label){this.label=label}});
async function run(){
    await vm.runInContext(html.split('<script>')[1].split('</script>')[0],context);
    assert.equal(get('status').textContent,'Installation unavailable');
    assert.match(get('note').textContent,/installer lock/);
    assert.match(get('note').textContent,/backup entry/);
    get('remove').onclick();
    assert.equal(get('status').textContent,'Removal unavailable');
    assert.match(get('note').textContent,/Avoid a global uninstall/);
    entry.Presence='Entry found';
    await get('refresh').onclick();
    assert.match(get('note').textContent,/MEthanol-specific/);
    get('install').onclick();
    response={Captures:[]};
    await get('refresh').onclick();
    assert.match(get('note').textContent,/Pull diagnostics/);
    assert.equal(get('status').textContent,'Installation unavailable');
    assert.equal(get('refresh').disabled,false);
    console.log('Offline install and removal views passed');
}
run().catch(err=>{console.error(err);process.exitCode=1});
