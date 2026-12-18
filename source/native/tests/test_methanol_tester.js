// Offline controller regression tests. Model the button list, not browser layout.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const html = fs.readFileSync(path.join(__dirname, '../../../docs/MEthanol/MEthanol-tester.html'), 'utf8');
const elements = new Map();
function element(id) {
    if (!elements.has(id)) elements.set(id, {
        style: {setProperty() {}}, classList: {add() {}, remove() {}},
        scrollTop: 0, clientWidth: 1280, click() { this.onclick(); },
        blur() {}, addEventListener(type, fn) { this[type] = fn; },
        getBoundingClientRect() { return {top: 0, bottom: 100}; },
        set innerHTML(text) {
            this.buttons = [...text.matchAll(/<button data-action="(act\d+)"([^>]*)>/g)]
                .filter(m => !m[2].includes('disabled'))
                .map(m => ({...element('button'), dataset: {action: m[1]}}));
        },
        querySelectorAll(q) { return q.includes('data-action') ? this.buttons : []; },
        querySelector: element,
    });
    return elements.get(id);
}
let key;
const document = {getElementById: element, documentElement: element('root'),
    querySelector: element, addEventListener(type, fn) { if (type === 'keydown') key = fn; }};
const context = vm.createContext({document, window: {matchMedia: () => ({}), addEventListener() {}}});
const run = source => vm.runInContext(source, context);
run(html.split('<script>')[1].split('</script>')[0]);
assert.equal(run('result().ready'), true);
function press(k, repeat=false, target={}) {
    let handled=false;
    key({key:k, repeat, target, preventDefault(){handled=true;}});
    return handled;
}
const initialFocus=run('focus');
assert.equal(press('PageDown'),false);
run("$('bimmulator').checked=true;$('bimmulator').onchange()");
assert.equal(press('PageDown',false,{tagName:'INPUT'}),false);
assert.equal(press('PageDown',true),true);
assert.notEqual(run('focus'),initialFocus);
element('screen').wheel({deltaX:0,deltaY:-100, preventDefault(){}});
assert.equal(run('focus'),initialFocus);
press('ArrowUp');
assert.equal(run('page'),7);
press('Backspace');press('Backspace',true);
assert.equal(run('pane'),'categories');
press('Backspace');press('ArrowDown');
assert.equal(run('page'),0);
press('ArrowLeft');press(' ');
assert.equal(run('pane'),'options');
press('Escape');press('Escape');
assert.equal(run('S.target'),40);
run("$('bimmulator').checked=false;$('bimmulator').onchange()");
assert.equal(press(' '),false);
run('turn(-1); turn(-1); push()');
assert.equal(run('page'), 0);
assert.equal(run('pane'), 'options');
run('turn(1); turn(1); back(); push()');
assert.equal(run('optionFocus[0]'), 2);
run('back(); back()');
assert.equal(run('focus'), 5);
run('verticalTilt(-1)');
assert.equal(run('page'), 7);
run('back(); back(); option(); turn(1); turn(1); turn(1)');
assert.equal(run('page'), 3);
assert.equal(run('S.target'), 40);
key({target: {}, key: 'Enter', repeat: true, preventDefault() {}});
assert.equal(run('pane'), 'categories');
run('push(); turn(1); turn(1)');
const remembered = run('optionKey[page]');
run("$('content').buttons.shift(); highlight()");
assert.equal(run('optionKey[page]'), remembered);
run("back(); back(); turn(1); $('pdc').checked=true; $('pdc').onchange(); turn(1); push()");
assert.equal(run('page'), -1);
run("$('pdc').checked=false; $('pdc').onchange()");
assert.equal(run('focus'), 0);
assert.equal(run('V.confirmed.join()'), 'false,true,false');
run("$('ethanol').value=''; $('ethanol').onchange()");
assert.equal(run('V.e'), 30);
run("$('park').checked=false; $('park').onchange(); setTarget(60); lock()");
assert.equal(run('S.target'), 40);
assert.equal(run('V.locked'), null);
run("startDemo(); $('ethanol').value='31'; $('ethanol').onchange(); lock()");
assert.equal(run('V.confirmed.join()'), 'false,true,true');
assert.equal(run('V.locked'), null);
run("startDemo(); V.availCDS=false; $('level').value='40'; $('level').onchange(); lock()");
assert.equal(run('V.confirmed.join()'), 'true,true,false');
assert.equal(run('V.locked'), null);
run("startDemo(); $('stopped').checked=false; $('stopped').onchange(); setTarget(60); lock()");
assert.equal(run('S.target'),40);
assert.equal(run('V.locked'),null);
run("startDemo(); $('level').value='80'; $('level').onchange()");
assert.equal(run('remain()'),19);
assert.equal(run('V.confirmed[2]'),true);
run("$('availCDS').checked=false; $('availCDS').onchange()");
assert.equal(run('remain()'),run('S.capacity*80/100'));
assert.equal(run('V.confirmed[2]'),false);
run("startDemo(); $('cdsLiters').value='22'; $('cdsLiters').onchange(); lock()");
assert.equal(run('V.locked'),null);
assert.equal(run('remain()'),22);
console.log('Offline tester controller checks passed');
