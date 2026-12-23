// gui_page.inc -- generated from gui_page.html by tools/embed_page.py: do not edit.
static const char *const PAGE[] = {
R"CSTARPAGE(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>C* 2027</title>
<!-- The page of the C* graphical interface (cstar --gui).  gui_server.cpp serves it;
     tools/embed_page.py turns this file into gui_page.inc after every change. -->
<style>
:root{
  --bg:#f6f7f9; --panel:#ffffff; --line:#dfe2e7; --ink:#1d2330; --muted:#5d6675; --faint:#626b78;
  --accent:#2370cd; --accent-ink:#ffffff; --sel:#cce3fd; --cur:#fff3c4; --curline:#f0b400;
  --err:#c42b2c; --errbg:#fde8e8; --ok:#087a1b; --warn:#8a5a00; --bp:#dc3c3d;
  --code-bg:#ffffff; --gutter:#f1f3f6; --surface:#ffffff; --never:#eef0f3;
  --mono: Consolas, "Cascadia Mono", Menlo, "DejaVu Sans Mono", monospace;
}
@media (prefers-color-scheme: dark){
  :root{
    --bg:#121417; --panel:#1b1e23; --line:#30353d; --ink:#e4e7ec; --muted:#a3abb8; --faint:#959dab;
    --accent:#338ced; --accent-ink:#0b0d10; --sel:#1757ac; --cur:#4a3d0f; --curline:#f0b400;
    --err:#f06a6a; --errbg:#3a1d1f; --ok:#3ccf56; --warn:#f2b84b; --bp:#f06a6a;
    --code-bg:#17191d; --gutter:#1f2227; --surface:#191919; --never:#26292f;
  }
}
*{box-sizing:border-box}
:focus-visible{outline:2px solid var(--accent);outline-offset:1px}
#codewrap:focus-within{box-shadow:inset 0 0 0 2px var(--accent)}
.sr{position:absolute;width:1px;height:1px;overflow:hidden;clip:rect(0 0 0 0);white-space:nowrap}
details.data{margin:4px 0 10px;font-size:12.5px}details.data summary{cursor:pointer;color:var(--accent)}
details.data table{max-height:260px;overflow:auto;display:block}
html,body{height:100%;margin:0}
body{background:var(--bg);color:var(--ink);font:14px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;display:flex;flex-direction:column}
button,select,input{font:inherit;color:inherit}
header{display:flex;align-items:center;gap:6px;padding:6px 10px;background:var(--panel);border-bottom:1px solid var(--line);flex-wrap:wrap}
header .brand{font-weight:700;margin-right:6px}
header .file{color:var(--muted);max-width:28em;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;margin-right:6px}
.sepv{width:1px;align-self:stretch;background:var(--line);margin:0 4px}
.btn{border:1px solid var(--line);background:var(--panel);border-radius:6px;padding:4px 9px;cursor:pointer;white-space:nowrap}
.btn:hover:not(:disabled){border-color:var(--accent)}
.btn:disabled{opacity:.45;cursor:default}
.btn.primary{background:var(--accent);color:var(--accent-ink);border-color:var(--accent)}
.btn.danger{color:var(--err)}
.toggle{display:flex;align-items:center;gap:4px;color:var(--muted);white-space:nowrap}
.toggle input[type=number]{width:4.6em;padding:2px 4px;border:1px solid var(--line);border-radius:4px;background:var(--panel)}
.pill{margin-left:auto;padding:2px 10px;border-radius:999px;border:1px solid var(--line);color:var(--muted);white-space:nowrap;flex:1 1 0;min-width:6em;max-width:max-content;overflow:hidden;text-overflow:ellipsis;text-align:center}
.pill.run{color:var(--accent);border-color:var(--accent)}
.pill.brk{color:var(--warn);border-color:var(--warn)}
.pill.err{color:var(--err);border-color:var(--err)}
.pill.ok{color:var(--ok);border-color:var(--ok)}
main{flex:1;display:grid;grid-template-columns:minmax(0,1fr) 6px minmax(0,1fr);min-height:0}
#split{cursor:col-resize;background:var(--line)}
@media (max-width:900px){ main{grid-template-columns:1fr !important;grid-template-rows:minmax(0,1fr) minmax(0,1fr)} #split{display:none} #side{border-top:1px solid var(--line)} }
/* editor */
#ed{display:flex;min-height:0;min-width:0;background:var(--code-bg);position:relative}
#gutter{width:58px;flex:none;overflow:hidden;background:var(--gutter);border-right:1px solid var(--line);position:relative;user-select:none}
#gutterIn{position:absolute;left:0;right:0;top:0}
.gl{height:20px;line-height:20px;font:13px/20px var(--mono);color:var(--faint);text-align:right;padding-right:8px;position:relative;cursor:pointer}
.gl.x{color:var(--muted)}
.gl.x::before{content:"";position:absolute;left:8px;top:8px;width:4px;height:4px;border-radius:50%;background:var(--line)}
.gl.bp::before{left:5px;top:4px;width:12px;height:12px;background:var(--bp);border-radius:50%}
.gl.bp.off::before{background:transparent;border:2px solid var(--bp)}
.gl.cur{color:var(--ink);font-weight:700}
.gl.cur::after{content:"\25B6";position:absolute;left:20px;top:0;color:var(--curline);font-size:11px}
.gl.err{color:var(--err);font-weight:700}
#codewrap{flex:1;position:relative;min-width:0;overflow:hidden}
#hl{position:absolute;left:0;right:0;top:0;pointer-events:none}
.hlbar{position:absolute;left:0;right:0;height:20px}
.hlbar.cur{background:var(--cur);border-left:3px solid var(--curline)}
.hlbar.err{background:var(--errbg)}
.hlbar.proc{background:var(--sel);opacity:.45}
#code{position:absolute;inset:0;width:100%;height:100%;resize:none;border:0;outline:0;margin:0;padding:0 10px;background:transparent;color:var(--ink);
  font:13px/20px var(--mono);white-space:pre;overflow:auto;tab-size:4;caret-color:var(--ink)}
#errtip{position:absolute;z-index:5;max-width:420px;background:var(--panel);border:1px solid var(--err);border-radius:6px;padding:6px 8px;font-size:12.5px;box-shadow:0 2px 10px rgba(0,0,0,.18);display:none}
/* right side */
#side{display:flex;flex-direction:column;min-height:0;min-width:0;background:var(--panel)}
.tabs{display:flex;border-bottom:1px solid var(--line);padding:0 6px}
.tab{padding:7px 12px;cursor:pointer;color:var(--muted);border:0;border-bottom:2px solid transparent;background:none;font:inherit}
.tab.on{color:var(--ink);border-bottom-color:var(--accent)}
.pane{flex:1;min-height:0;display:none;flex-direction:column}
.pane.on{display:flex}
#out{flex:1;margin:0;padding:8px 10px;overflow:auto;font:13px/1.45 var(--mono);white-space:pre-wrap;word-break:break-word}
#out .cmd{color:var(--accent)}
#out .note{color:var(--muted);font-style:italic}
#out .errl{color:var(--err)}
#out a{color:var(--err);cursor:pointer;text-decoration:underline dotted}
#out .inp{color:var(--ok)}
.inrow{display:flex;gap:6px;align-items:center;border-top:1px solid var(--line);padding:6px 8px}
.inrow label{color:var(--muted);font:12px var(--mono);white-space:nowrap}
.inrow input{flex:1;border:1px solid var(--line);border-radius:5px;padding:5px 7px;background:var(--code-bg);font:13px var(--mono)}
.scroll{flex:1;overflow:auto;padding:10px 12px}
h3{font-size:13px;margin:14px 0 6px;color:var(--muted);text-transform:uppercase;letter-spacing:.04em}
h3:first-child{margin-top:0}
table.t{border-collapse:collapse;width:100%;font-size:13px}
table.t th{text-align:left;color:var(--muted);font-weight:600;border-bottom:1px solid var(--line);padding:3px 6px;position:sticky;top:-10px;background:var(--panel)}
table.t td{padding:3px 6px;border-bottom:1px solid var(--line);font-family:var(--mono)}
table.t tr.cur td{background:var(--cur)}
table.t td.l{color:var(--accent);cursor:pointer;text-decoration:underline dotted}
.st{display:inline-flex;align-items:center;gap:4px}
.st i{width:8px;height:8px;border-radius:50%;display:inline-block}
.tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(120px,1fr));gap:8px}
.tile{border:1px solid var(--line);border-radius:8px;padding:8px 10px}
.tile .k{font-size:12px;color:var(--muted)}
.tile .v{font-size:20px;font-weight:650;font-variant-numeric:tabular-nums}
.tile .s{font-size:11.5px;color:var(--faint)}
.msg{padding:8px 10px;border-radius:6px;border:1px solid var(--line);margin:6px 0;font-size:13px}
.msg.err{border-color:var(--err);background:var(--errbg)}
.msg.warn{border-color:var(--warn)}
.muted{color:var(--muted)}
.watch{display:flex;gap:6px;margin-bottom:6px}
.watch input{flex:1;border:1px solid var(--line);border-radius:5px;padding:4px 7px;background:var(--code-bg);font:13px var(--mono)}
.wv{border:1px solid var(--line);border-radius:6px;margin:6px 0}
.wv .wh{display:flex;justify-content:space-between;align-items:center;padding:3px 8px;background:var(--gutter);font:12.5px var(--mono)}
.wv pre{margin:0;padding:6px 8px;font:12.5px/1.4 var(--mono);white-space:pre-wrap;max-height:220px;overflow:auto}
.x{cursor:pointer;color:var(--faint);border:0;background:none}
canvas{display:block;width:100%}
.chartbox{position:relative;border:1px solid var(--line);border-radius:8px;padding:8px}
.legend{display:flex;align-items:center;gap:6px;font-size:12px;color:var(--muted);margin-top:4px}
.legend .ramp{height:10px;width:140px;border-radius:3px}
#tip{position:fixed;z-index:9;pointer-events:none;background:var(--panel);border:1px solid var(--line);border-radius:6px;padding:5px 8px;font-size:12.5px;box-shadow:0 2px 10px rgba(0,0,0,.18);display:none;white-space:nowrap}
/* help */
#helpPane{flex-direction:row}
#helpNav{width:190px;flex:none;border-right:1px solid var(--line);overflow:auto;padding:8px}
#helpNav input{width:100%;border:1px solid var(--line);border-radius:5px;padding:4px 7px;background:var(--code-bg);margin-bottom:6px}
#helpNav button{display:block;width:100%;text-align:left;border:0;background:none;padding:4px 6px;border-radius:5px;cursor:pointer;color:var(--muted)}
#helpNav button.on{background:var(--sel);color:var(--ink)}
#helpBody{flex:1;overflow:auto;padding:10px 16px;font-size:13.5px}
#helpBody h2{font-size:17px;margin:4px 0 8px}
#helpBody h4{margin:14px 0 4px;font-size:14px}
#helpBody code,#helpBody pre{font-family:var(--mono);font-size:12.5px;background:var(--gutter);border-radius:4px}
#helpBody code{padding:0 3px}
#helpBody pre{padding:6px 8px;overflow:auto}
#helpBody .ref{color:var(--muted);font-size:12.5px}
#helpBody table{border-collapse:collapse;margin:6px 0}
#helpBody td,#helpBody th{border-bottom:1px solid var(--line);padding:3px 8px 3px 0;text-align:left;vertical-align:top}
#helpBody .hit{background:var(--cur)}
/* dialog */
dialog{border:1px solid var(--line);border-radius:10px;background:var(--panel);color:var(--ink);padding:0;width:min(640px,92vw)}
dialog::backdrop{background:rgba(0,0,0,.35)}
.dh{padding:10px 14px;border-bottom:1px solid var(--line);font-weight:650}
.db{padding:10px 14px}
.df{padding:10px 14px;border-top:1px solid var(--line);display:flex;gap:8px;justify-content:flex-end}
#lsPath{width:100%;border:1px solid var(--line);border-radius:5px;padding:5px 7px;background:var(--code-bg);font:13px var(--mono)}
#lsList{height:300px;overflow:auto;border:1px solid var(--line);border-radius:6px;margin-top:8px}
#lsList div{padding:4px 10px;cursor:pointer;font-size:13.5px}
#lsList div:hover{background:var(--sel)}
#lsList div.sel{background:var(--sel)}
#lsName{width:100%;border:1px solid var(--line);border-radius:5px;padding:5px 7px;background:var(--code-bg);margin-top:8px;font:13px var(--mono)}
kbd{font:11.5px var(--mono);border:1px solid var(--line);border-bottom-width:2px;border-radius:4px;padding:0 4px}
</style>
</head>
<body>
<header aria-label="C* toolbar">
  <span class="brand">C* 2027</span>
  <span class="file" id="fileName">no file</span>
  <button class="btn" id="bOpen" title="Open a C* file (Ctrl+O)">Open</button>
  <button class="btn" id="bNew" title="Start a new file">New</button>
  <button class="btn" id="bSave" title="Save (Ctrl+S)">Save</button>
  <span class="sepv"></span>
  <button class="btn" id="bCompile" title="Save and compile (Ctrl+B)">Compile</button>
  <button class="btn primary" id="bRun" title="Compile if needed and run from the start (F5)">Run</button>
  <button class="btn" id="bCont" title="Continue after a breakpoint (F8)">Continue</button>
  <button class="btn" id="bStep" title="Run the stopped process to its next line (F10)">Step</button>
  <button class="btn danger" id="bStop" title="Stop the running program as at a breakpoint (Shift+F5)">Stop</button>
  <span class="sepv"></span>
  <label class="toggle" title="Record processor utilization over time while the program runs (PROFILE command)"><input type="checkbox" id="cProf"> Profile every <input type="number" id="nStep" value="100" min="10" step="10" aria-label="profile interval in time units"> time units</label>
  <label class="toggle" title="Compile in MPI mode (MPI ON); needs a multicomputer ARCHITECTURE"><input type="checkbox" id="cMpi"> MPI</label>
  <span id="status" class="pill" role="status" aria-live="polite">starting</span>
  <button class="btn" id="bText" title="Text size (Ctrl+Alt+=): normal, large, larger" aria-label="Text size" style="padding:4px 7px">A<span style="font-size:1.2em">A</span></button>
  <button class="btn" id="bHelp" title="Help (F1)">Help</button>
  <button class="btn" id="bQuit" title="End the GUI and the simulator">Quit</button>
</header>
<main>
  <section id="ed">
    <div id="gutter"><div id="gutterIn"></div></div>
    <div id="codewrap"><div id="hl"></div><textarea id="code" aria-label="C* program editor" spellcheck="false" wrap="off" autocomplete="off" autocapitalize="off"></textarea></div>
    <div id="errtip"></div>
  </section>
  <div id="split"></div>
  <section id="side">
    <div class="tabs" role="tablist" aria-label="Panels (Alt+1 to Alt+4)">
      <button class="tab on" role="tab" id="t-consolePane" aria-controls="consolePane" aria-selected="true" data-p="consolePane">Console</button>
      <button class="tab" role="tab" id="t-debugPane" aria-controls="debugPane" aria-selected="false" tabindex="-1" data-p="debugPane">Debug</button>
      <button class="tab" role="tab" id="t-profPane" aria-controls="profPane" aria-selected="false" tabindex="-1" data-p="profPane">Profile</button>
      <button class="tab" role="tab" id="t-helpPane" aria-controls="helpPane" aria-selected="false" tabindex="-1" data-p="helpPane">Help</button>
    </div>
    <div class="pane on" id="consolePane" role="tabpanel" aria-labelledby="t-consolePane">
      <pre id="out" role="log" aria-label="Console output" tabindex="0"></pre>
      <div class="inrow"><label id="inLabel" for="inLine">command *</label><input id="inLine" placeholder="a simulator command, e.g. WRITE 0 x   (HELP lists them)"><button class="btn" id="bClear" title="Clear the console">Clear</button></div>
    </div>
    <div class="pane" id="debugPane" role="tabpanel" aria-labe)CSTARPAGE",
R"CSTARPAGE(lledby="t-debugPane"><div class="scroll" id="debug"></div></div>
    <div class="pane" id="profPane" role="tabpanel" aria-labelledby="t-profPane"><div class="scroll" id="prof"></div></div>
    <div class="pane" id="helpPane" role="tabpanel" aria-labelledby="t-helpPane"><nav id="helpNav" aria-label="Help topics"></nav><div id="helpBody" tabindex="-1"></div></div>
  </section>
</main>
<div id="tip" aria-hidden="true"></div>
<div id="announce" class="sr" aria-live="assertive"></div>
<dialog id="dlg" aria-labelledby="dlgTitle">
  <div class="dh" id="dlgTitle">Open</div>
  <div class="db">
    <input id="lsPath" aria-label="Folder" title="Folder: type a path and press Enter">
    <div id="lsList" role="listbox" aria-label="Files and folders"></div>
    <input id="lsName" aria-label="File name" placeholder="file name, e.g. sum.c">
  </div>
  <div class="df"><button class="btn" id="dlgCancel">Cancel</button><button class="btn primary" id="dlgOk">Open</button></div>
</dialog>
<script>
"use strict";
const TOKEN = new URLSearchParams(location.search).get("t") || "";
const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"]/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
let INFO = {cwd:"", sep:"/", file:""};
let FILE = "";                 // the absolute path of the file in the editor
let savedText = "";            // the text last saved
let compiledText = null;       // the text last compiled without errors
let ST = {open:false, ran:false, ps:"NONE", breaks:[], exec:[], processes:[], util:[]};
let ALIVE = false, BUSY = true, CHILDDIR = "";
let since = 0;
const queue = [];              // commands waiting to be sent
const BPS = new Set();         // breakpoints the user set (line numbers)
let ERRS = [];                 // compilation errors: {line, col, code, text}
let PROF = [];                 // profile rows {t, step, first, u}
let WATCH = [];                // watched variables {expr, text}
let running = false;           // RUN/CONTINUE/STEP in progress
let SETUP = 0;                 // > 0 while Compile/Run send their own commands (CLOSE, OPEN, BREAK, PROFILE)
const pendingInput = [];       // console lines typed during SETUP: sent once the program runs
let selProc = null;            // process highlighted in the editor
const LH = 20;                 // editor line height (px)

async function api(path, opt = {}) {
  const r = await fetch(path, {method: opt.body !== undefined || opt.post ? "POST" : "GET",
    headers: {"X-Token": TOKEN}, body: opt.body});
  const j = await r.json().catch(() => ({}));
  if (!r.ok) throw Object.assign(new Error(j.error || r.statusText), {status: r.status});
  return j;
}

/* ------------------------------------------------------------ console */
const OUT = $("out");
function emit(text, cls) {
  const near = OUT.scrollHeight - OUT.scrollTop - OUT.clientHeight < 40;
  if (cls) { const s = document.createElement("span"); s.className = cls; s.textContent = text; OUT.appendChild(s); }
  else OUT.appendChild(document.createTextNode(text));
  while (OUT.childNodes.length > 4000) OUT.removeChild(OUT.firstChild);
  if (near) OUT.scrollTop = OUT.scrollHeight;
}
// program output: link compilation-error codes and run-time halts to their help
function emitOutput(text) {
  const parts = text.split(/(\^ ?\d+|\*\*\* HALT AT \d+[^\n]*|\*\*\* DEADLOCK AT \d+[^\n]*)/);
  for (const p of parts) {
    if (!p) continue;
    let m;
    if ((m = /^\^ ?(\d+)$/.exec(p))) {
      const a = document.createElement("a"); a.textContent = p; a.title = "explain error " + m[1];
      a.onclick = () => showHelp("errors", "e" + m[1]); OUT.appendChild(a);
    } else if (/^\*\*\* (HALT|DEADLOCK)/.test(p)) {
      const a = document.createElement("a"); a.textContent = p; a.title = "explain this halt";
      a.onclick = () => showHelp("runtime", haltKey(p)); OUT.appendChild(a);
    } else emit(p);
  }
  OUT.scrollTop = OUT.scrollHeight;
}
$("bClear").onclick = () => { OUT.textContent = ""; };

/* ------------------------------------------------------------ simulator commands */
// The simulator numbers the commands it reads: its state record carries seq, the number of
// commands done.  Output that arrives after record seq = k belongs to command k + 1.  So
// each command sent gets a number, and its output and its end are found by that number.
const CMDS = new Map();        // command number -> {quiet, out, resolve}
let submitted = 0;             // commands sent to this simulator (numbered from 1)
let doneSeq = 0;               // seq of the last state record
let posting = false, postEpoch = 0;   // a poll that began before a command was posted is stale
// Send commands; resolves with {state, out} when the last one is done.
// n: how many of the lines are commands (WRITE of an array reads one more line).
function cmd(lines, quiet = true, n) {
  if (typeof lines === "string") lines = [lines];
  return new Promise(resolve => { queue.push({lines, quiet, n: n || lines.length, resolve}); pump(); });
}
async function pump() {
  if (!queue.length || posting || CMDS.size || BUSY || !ALIVE) return;
  const c = queue.shift(), first = submitted + 1;
  for (let i = 0; i < c.n; i++) CMDS.set(first + i, {quiet: c.quiet, out: "", resolve: i === c.n - 1 ? c.resolve : null});
  submitted += c.n;
  if (!c.quiet) for (const l of c.lines) emit("* " + l + "\n", "cmd");
  BUSY = true; posting = true; render();
  try {
    const r = await api("/api/cmd?n=" + c.n, {body: c.lines.join("\n") + "\n"});
    if (r.first !== first) {           // out of step with the server: renumber
      const moved = [];
      for (let i = 0; i < c.n; i++) { moved.push(CMDS.get(first + i)); CMDS.delete(first + i); }
      moved.forEach((m, i) => m && CMDS.set(r.first + i, m));
      submitted = r.first + c.n - 1;
    }
  } catch (e) {
    for (let i = 0; i < c.n; i++) CMDS.delete(first + i);
    submitted -= c.n;
    c.resolve({state: ST, out: "", error: e.message});
    BUSY = false;
  }
  posting = false; postEpoch++;
}
function finishAll(extra) {
  for (const k of [...CMDS.keys()].sort((a, b) => a - b)) { const f = CMDS.get(k); CMDS.delete(k); if (f.resolve) f.resolve(Object.assign({state: ST, out: f.out}, extra)); }
}
async function poll() {
  try {
    const ep = postEpoch;
    const r = await api("/api/poll?since=" + since);
    for (const e of r.events) { since = e.s; onEvent(e); }
    const wasAlive = ALIVE, fresh = !posting && ep === postEpoch;
    ALIVE = r.alive; CHILDDIR = r.dir;
    if (fresh) {
      if (!r.busy && CMDS.size) finishAll({});       // lost track (should not happen)
      if (!r.busy) submitted = r.submitted;
      BUSY = r.busy;
    } else BUSY = BUSY || r.busy;
    if (!ALIVE && wasAlive) restartChild(CHILDDIR);
    pump(); flushInput(); render();
    setTimeout(poll, BUSY ? 120 : 400);
  } catch (e) {
    $("status").textContent = "GUI server not running"; $("status").className = "pill err";
    setTimeout(poll, 2000);
  }
}
function onEvent(e) {
  if (e.t === "O") {
    const f = CMDS.get(doneSeq + 1);
    if (f) f.out += e.d;
    if (!f || !f.quiet) emitOutput(e.d);
  } else if (e.t === "S") {
    ST = e.d || ST;
    doneSeq = ST.seq;
    for (const k of [...CMDS.keys()].sort((a, b) => a - b)) {
      if (k > doneSeq) break;
      const f = CMDS.get(k); CMDS.delete(k);
      if (f.resolve) f.resolve({state: ST, out: f.out});
    }
    if (!CMDS.size) running = false;
    BUSY = CMDS.size > 0;
    afterState();
  } else if (e.t === "P") {
    PROF.push(e.d); profDirty = true;
  } else if (e.t === "X") {
    finishAll({ended: true});
    running = false; submitted = 0; doneSeq = 0;
    emit("\n[the simulator ended; a new one is started]\n", "note");
    ST = {open:false, ran:false, ps:"NONE", breaks:[], exec:[], processes:[], util:[]};
    compiledText = null;
  }
}
function restartChild(dir) {
  finishAll({ended: true});
  submitted = 0; doneSeq = 0; BUSY = true;
  return api("/api/restart?dir=" + encodeURIComponent(dir || ""), {post: true}).catch(() => {});
}
function waitIdle() {
  return new Promise(res => { const t = () => (!BUSY && !CMDS.size && !posting && ALIVE) ? res() : setTimeout(t, 60); t(); });
}

/* ------------------------------------------------------------ files */
const dirname = p => p.slice(0, Math.max(p.lastIndexOf("/"), p.lastIndexOf("\\")));
const basename = p => p.slice(Math.max(p.lastIndexOf("/"), p.lastIndexOf("\\")) + 1);
const joinPath = (d, n) => (/[\\/]$/.test(d) ? d : d + INFO.sep) + n;
const CODE = $("code");
function setFile(path, text) {
  FILE = path; CODE.value = text; savedText = text; compiledText = null; ERRS = []; BPS.clear();
  PROF = []; selProc = null;
  $("fileName").textContent = path ? basename(path) : "untitled";
  $("fileName").title = path;
  document.title = (path ? basename(path) : "untitled") + " - C* 2027";
  localStorage.setItem("cstar.file", path);
  drawEditor(); render();
}
async function openPath(path) {
  try { const r = await api("/api/file?path=" + encodeURIComponent(path)); setFile(path, r.text.replace(/\r\n/g, "\n")); }
  catch (e) { alert("Cannot open " + path); }
}
async function save() {
  if (!FILE) { const p = await fileDialog("Save as", true); if (!p) return false; FILE = p; setFile(p, CODE.value); }
  try { await api("/api/file?path=" + encodeURIComponent(FILE), {body: CODE.value}); savedText = CODE.value; render(); return true; }
  catch (e) { alert("Cannot save " + FILE + ": " + e.message); return false; }
}
// the Open / Save as dialog
let dlgDir = "", dlgResolve = null, dlgSave = false;
function fileDialog(title, saving) {
  dlgSave = saving;
  $("dlgTitle").textContent = title; $("dlgOk").textContent = saving ? "Save" : "Open";
  $("lsName").value = saving ? "program.c" : "";
  listDir(FILE ? dirname(FILE) : (localStorage.getItem("cstar.dir") || INFO.cwd));
  $("dlg").showModal();
  return new Promise(res => dlgResolve = res);
}
async function listDir(d) {
  try {
    const r = await api("/api/ls?dir=" + encodeURIComponent(d));
    if (!r.ok) { $("lsList").innerHTML = '<div class="muted">cannot read this folder</div>'; return; }
    dlgDir = r.dir; $("lsPath").value = r.dir; localStorage.setItem("cstar.dir", r.dir);
    const L = $("lsList"); L.innerHTML = "";
    const up = dirname(r.dir.replace(/[\\/]$/, ""));
    if (up && up !== r.dir) { const u = document.createElement("div"); u.textContent = "\u2191 .."; u.tabIndex = 0; u.setAttribute("role", "option"); u.setAttribute("aria-label", "parent folder"); u.onkeydown = ev => { if (ev.key === "Enter") u.onclick(); }; u.onclick = () => listDir(up.length < 3 && INFO.sep === "\\" ? up + "\\" : up || "/"); L.appendChild(u); }
    for (const it of r.items) {
      const e = document.createElement("div");
      e.textContent = (it.d ? "\ud83d\udcc1 " : "\u00a0\u00a0\u00a0\u00a0") + it.n;
      e.onclick = () => { if (it.d) listDir(joinPath(r.dir, it.n)); else { $("lsName").value = it.n; [...L.children].forEach(c => c.classList.remove("sel")); e.classList.add("sel"); } };
      e.ondblclick = () => { if (!it.d) { $("lsName").value = it.n; dlgDone(); } };
      e.tabIndex = 0; e.setAttribute("role", "option"); e.setAttribute("aria-label", (it.d ? "folder " : "file ") + it.n);
      e.onkeydown = ev => { if (ev.key === "Enter") { if (it.d) e.onclick(); else e.ondblclick(); } else if (ev.key === "ArrowDown" && e.nextSibling) { ev.preventDefault(); e.nextSibling.focus(); } else if (ev.key === "ArrowUp" && e.previousSibling) { ev.preventDefault(); e.previousSibling.focus(); } };
      L.appendChild(e);
    }
  } catch (e) {}
}
function dlgDone() {
  const n = $("lsName").value.trim();
  if (!n) return;
  $("dlg").close(); const r = dlgResolve; dlgResolve = null;
  r && r(/^([a-zA-Z]:|[\\/])/.test(n) ? n : joinPath(dlgDir, n));
}
$("dlgOk").onclick = dlgDone;
$("dlgCancel").onclick = () => { $("dlg").close(); dlgResolve && dlgResolve(null); dlgResolve = null; };
$("lsPath").onkeydown = e => { if (e.key === "Enter") listDir($("lsPath").value); };
$("lsName").onkeydown = e => { if (e.key === "Enter") dlgDone(); };
$("bOpen").onclick = async () => { if (!confirmDiscard()) return; const p = await fileDialog("Open a C* program", false); if (p) openPath(p); };
$("bNew").onclick = () => { if (!confirmDiscard()) return; setFile("", "#include <stdlib.h>\n\nmain()\n{\n    int i;\n\n}\n"); };
$("bSave").onclick = save;
function confirmDiscard() { return CODE.value === savedText || confirm("Discard the changes to " + (FILE ? basename(FILE) : "this file") + "?"); }
window.addEventListener("beforeunload", e => { if (CODE.value !== savedText) { e.preventDefault(); e.returnValue = ""; } });

/* ------------------------------------------------------------ compile, run, debug */
async function compile() {
  SETUP++;
  try { return await compileSteps(); } finally { SETUP--; render(); }
}
async function compileSteps() {
  if (BUSY && !CMDS.size) await waitIdle();
  if (running) return false;
  if (!await save()) return false;
  const dir = dirname(FILE), name = basename(FILE);
  if (!ALIVE || CHILDDIR !== dir) { await restartChild(dir); await waitIdle(); }
  showTab("consolePane");
  ERRS = []; PROF = []; selProc = null;
  emit("\n");
  await cmd("CLOSE");
  await cmd("MPI " + ($("cMpi").checked ? "ON" : "OFF"));
  const r = await cmd("OPEN " + name, false);
  parseErrors(r.out);
  for (const er of ERRS) {             // one line per error, with its explanation
    const d = document.createElement("div"); d.className = "errl";
    const a = document.createElement("a"); a.textContent = "line " + er.line + ": error " + er.code + " (" + errName(er.code) + ")";
    a.onclick = () => showHelp("errors", "e" + er.code);
    d.appendChild(a); d.appendChild(document.createTextNode(" " + errHelp(er.code) + (er.include ? "  [" + er.include + "]" : "")));
    OUT.appendChild(d);
  }
  OUT.scrollTop = OUT.scrollHeight;
  if (!r.state.open) { drawEditor(); render(); if (ERRS.length) gotoLine(ERRS[0].line); return false; }
  compiled)CSTARPAGE",
R"CSTARPAGE(Text = CODE.value;
  await syncBreaks();
  drawEditor(); render();
  return true;
}
// Set the user's breakpoints in the simulator (only on executable lines).
async function syncBreaks() {
  if (!ST.open) return;
  const ex = new Set(ST.exec), want = [...BPS].filter(l => ex.has(l)), have = new Set(ST.breaks);
  const lines = [];
  for (const l of have) if (!BPS.has(l)) lines.push("CLEAR BREAK " + l);
  for (const l of want) if (!have.has(l)) lines.push("BREAK " + l);
  if (lines.length) await cmd(lines);
}
async function run() {
  if (running || SETUP) return;
  SETUP++;
  try { if (!await runSetup()) { pendingInput.length = 0; return; } } finally { SETUP--; }
  go("RUN");
}
async function runSetup() {
  if (compiledText !== CODE.value || !ST.open) { if (!await compile()) return false; }
  await syncBreaks();
  if ($("cProf").checked && ST.nproc > 0) {
    const last = Math.min(ST.nproc, 1024) - 1, step = Math.max(10, +$("nStep").value || 100);
    await cmd("PROFILE 0:" + last + " " + step);
  } else await cmd("PROFILE OFF");
  PROF = []; profDirty = true; selProc = null;
  showTab("consolePane");
  emit("\n");
  return true;
}
// Lines typed while Compile/Run were still preparing go to the program once it runs.
function flushInput() {
  if (!pendingInput.length || SETUP || posting || !running || !CMDS.size) return;
  while (pendingInput.length) api("/api/input", {body: pendingInput.shift()}).catch(() => {});
}
function go(c) {
  running = true; render();
  cmd(c, false).then(() => { running = false; render(); if (ST.ps === "BREAK") refreshWatches(); });
}
$("bCompile").onclick = compile;
$("bRun").onclick = run;
$("bCont").onclick = () => { if (!running && ST.ps === "BREAK") { syncBreaks().then(() => go("CONTINUE")); } };
$("bStep").onclick = () => { if (!running && ST.ps === "BREAK") go("STEP 1"); };
$("bStop").onclick = () => { if (BUSY) api("/api/stop", {post: true}); };
$("bQuit").onclick = async () => {
  if (!confirmDiscard()) return;
  try { await api("/api/quit", {post: true}); } catch (e) {}
  document.body.innerHTML = '<p style="padding:2em">The C* GUI has ended. You can close this tab.</p>';
};
$("cMpi").onchange = () => { compiledText = null; render(); };

// console input: a command when the simulator waits for one, else input for the program
const hist = []; let hpos = 0;
$("inLine").onkeydown = async e => {
  const I = $("inLine");
  if (e.key === "ArrowUp" && hist.length) { hpos = Math.max(0, hpos - 1); I.value = hist[hpos] || ""; e.preventDefault(); return; }
  if (e.key === "ArrowDown" && hist.length) { hpos = Math.min(hist.length, hpos + 1); I.value = hist[hpos] || ""; e.preventDefault(); return; }
  if (e.key !== "Enter") return;
  const v = I.value; I.value = "";
  if (SETUP || (running && posting)) { emit(v + "\n", "inp"); pendingInput.push(v); flushInput(); return; }   // the program has not started yet
  if (BUSY) { emit(v + "\n", "inp"); api("/api/input", {body: v}).catch(() => {}); return; }
  if (!v.trim()) return;
  hist.push(v); hpos = hist.length;
  const w = v.trim().split(/\s+/)[0].toUpperCase();
  if (/^(R|RUN|C|CONTINUE|S|STEP)$/.test(w)) { running = true; }
  if (/^(E|EXIT)$/.test(w)) { emit("(EXIT ends this simulator; a new one starts. Use Quit to end the GUI.)\n", "note"); }
  const r = await cmd(v, false);
  running = false;
  if (/^(B|BREAK)$/.test(w) || /^CLEAR$/.test(w)) { BPS.clear(); for (const l of r.state.breaks) BPS.add(l); }
  drawEditor(); render();
};

/* ------------------------------------------------------------ state, status */
function afterState() {
  if (ST.ps === "BREAK" && ST.line) { selProc = null; gotoLine(ST.line); }
  else if (/CHK|DEAD/.test(ST.ps) && ST.line) gotoLine(ST.line);
  if (ST.ps === "BREAK" && !running && !CMDS.size) refreshWatches();
  drawEditor(); renderDebug(); profDirty = true;
}
function psText() {
  if (!ALIVE) return ["simulator not running", "err"];
  if (SETUP) return ["compiling\u2026", "run"];
  if (running) return ["running\u2026 (Stop: Shift+F5)", "run"];
  if (BUSY) return ["waiting for input", "brk"];
  if (!ST.open) return [compiledText === null && ERRS.length ? ERRS.length + " compile error" + (ERRS.length > 1 ? "s" : "") : "not compiled", ERRS.length ? "err" : ""];
  if (!ST.ran || ST.ps === "NONE") return ["compiled", "ok"];
  if (ST.ps === "BREAK") return ["stopped at line " + ST.line + " (process " + ST.pid + ")", "brk"];
  if (ST.ps === "FIN") return ["finished", "ok"];
  if (ST.ps === "DEAD") return ["deadlock", "err"];
  return ["halted at line " + ST.line + " (" + (HALTS[ST.ps] || ST.ps) + ")", "err"];
}
function render() {
  const [t, c] = psText();
  if ($("status").textContent !== t) { $("status").textContent = t; $("status").title = t; }   // changed text only: screen readers announce it
  $("status").className = "pill " + c;
  const idle = ALIVE && !BUSY && !running && !SETUP;
  $("bRun").disabled = !idle;
  $("bCompile").disabled = !idle;
  $("bCont").disabled = !(idle && ST.ps === "BREAK");
  $("bStep").disabled = !(idle && ST.ps === "BREAK");
  $("bStop").disabled = !(running || BUSY);
  $("bSave").textContent = CODE.value !== savedText ? "Save*" : "Save";
  $("inLabel").textContent = BUSY ? "input \u2192" : "command *";
  $("inLine").placeholder = BUSY ? "input for the program (or the answer the simulator asks for)" : "a simulator command, e.g. WRITE 0 x   (HELP lists them)";
}

/* ------------------------------------------------------------ editor */
const GIN = $("gutterIn"), HL = $("hl");
function lineCount() { return CODE.value.split("\n").length; }
function drawEditor() {
  const n = lineCount(), ex = new Set(ST.open && compiledText === CODE.value ? ST.exec : []);
  const errLines = new Map(ERRS.filter(e => e.line > 0).map(e => [e.line, e]));
  const cur = ST.ps === "BREAK" || /CHK|DEAD/.test(ST.ps) ? ST.line : 0;
  let h = "";
  for (let i = 1; i <= n; i++) {
    let c = "gl";
    if (ex.has(i)) c += " x";
    if (BPS.has(i)) c += " bp" + (ST.open && compiledText === CODE.value && !ex.has(i) ? " off" : "");
    if (i === cur) c += " cur";
    if (errLines.has(i)) c += " err";
    h += '<div class="' + c + '" data-l="' + i + '">' + i + "</div>";
  }
  GIN.innerHTML = h;
  let b = "";
  if (cur && compiledText === CODE.value) b += '<div class="hlbar ' + (ST.ps === "BREAK" ? "cur" : "err") + '" style="top:' + (cur - 1) * LH + 'px"></div>';
  for (const l of errLines.keys()) b += '<div class="hlbar err" style="top:' + (l - 1) * LH + 'px"></div>';
  if (ST.ps === "DEAD" && compiledText === CODE.value)       // where the blocked processes wait
    for (const l of new Set(ST.processes.filter(p => p.state === "BLOCKED").map(p => p.line)))
      b += '<div class="hlbar err" style="top:' + (l - 1) * LH + 'px" title="blocked processes wait here"></div>';
  if (selProc) b += '<div class="hlbar proc" style="top:' + (selProc - 1) * LH + 'px"></div>';
  HL.innerHTML = b;
  syncScroll();
}
function syncScroll() {
  GIN.style.transform = "translateY(" + -CODE.scrollTop + "px)";
  HL.style.transform = "translate(" + -CODE.scrollLeft + "px," + -CODE.scrollTop + "px)";
}
CODE.addEventListener("scroll", syncScroll);
let lastLines = 0;
CODE.addEventListener("input", () => {
  const n = lineCount();
  if (n !== lastLines) { lastLines = n; drawEditor(); }
  render();
});
let escTab = false;   // Esc, then Tab: leave the editor (keyboard users), as Tab otherwise indents
CODE.addEventListener("keydown", e => {
  if (e.key === "Escape") { escTab = true; return; }
  if (e.key === "Tab" && escTab) { escTab = false; return; }
  escTab = false;
  if (e.key === "Tab" && !e.ctrlKey) {
    e.preventDefault();
    const s = CODE.selectionStart, t = CODE.selectionEnd;
    CODE.setRangeText("    ", s, t, "end");
    CODE.dispatchEvent(new Event("input"));
  } else if (e.key === "Enter") {      // keep the indentation of the line
    const s = CODE.selectionStart, ls = CODE.value.lastIndexOf("\n", s - 1) + 1;
    const ind = /^[ \t]*/.exec(CODE.value.slice(ls, s))[0];
    if (ind) { e.preventDefault(); CODE.setRangeText("\n" + ind, s, CODE.selectionEnd, "end"); CODE.dispatchEvent(new Event("input")); }
  }
});
GIN.addEventListener("click", e => {
  const d = e.target.closest(".gl"); if (!d) return;
  toggleBreak(+d.dataset.l);
});
async function toggleBreak(l) {
  if (BPS.has(l)) BPS.delete(l); else {
    if (ST.open && compiledText === CODE.value && !ST.exec.includes(l)) {
      const nx = ST.exec.find(x => x > l);                  // move to the next executable line
      if (!nx) return;
      l = nx;
    }
    BPS.add(l);
  }
  drawEditor();
  if (ST.open && compiledText === CODE.value && !running && !BUSY) await syncBreaks();
}
function gotoLine(l) {
  if (!l) return;
  const top = (l - 1) * LH, h = CODE.clientHeight;
  if (top < CODE.scrollTop + LH || top > CODE.scrollTop + h - 2 * LH) CODE.scrollTop = Math.max(0, top - h / 3);
  syncScroll();
}
function caretLine() { return CODE.value.slice(0, CODE.selectionStart).split("\n").length; }
// tooltip with the explanation of a compilation error
GIN.addEventListener("mousemove", e => {
  const d = e.target.closest(".gl"), tip = $("errtip");
  const er = d && ERRS.find(x => x.line === +d.dataset.l);
  if (!er) { tip.style.display = "none"; return; }
  tip.innerHTML = "<b>error " + er.code + ": " + esc(errName(er.code)) + "</b><br>" + esc(errHelp(er.code)) + '<br><span class="muted">click the console link for more</span>';
  tip.style.display = "block"; tip.style.left = "62px"; tip.style.top = (d.getBoundingClientRect().top - $("ed").getBoundingClientRect().top + 22) + "px";
});
GIN.addEventListener("mouseleave", () => $("errtip").style.display = "none");

// errors in the OPEN output: "   12 source line" then " ****      ^14"
function parseErrors(out) {
  ERRS = [];
  const L = out.split("\n");
  for (let i = 0; i < L.length; i++) {
    let m = /^ \*{4}(\s*)\^ ?(\d+)/.exec(L[i]);
    if (m) {
      for (let k = i - 1; k >= 0; k--) {
        const s = /^\s*(\d+) /.exec(L[k]);
        if (s) { ERRS.push({line: +s[1], col: L[i].indexOf("^") - 5, code: +m[2]}); break; }
      }
      continue;
    }
    m = /^ \*{4} in (.+), line (\d+) \(error (\d+)\)/.exec(L[i]);
    if (m && ERRS.length) ERRS[ERRS.length - 1].include = m[1] + ", line " + m[2] + " (error " + m[3] + ")";
  }
}

/* ------------------------------------------------------------ debug pane */
const SCOL = {RUNNING:"var(--accent)", READY:"var(--ok)", BLOCKED:"var(--err)", DELAYED:"var(--warn)", SPINNING:"var(--warn)"};
function renderDebug() {
  const D = $("debug");
  let h = "";
  const [t, c] = psText();
  if (!ST.ran) {
    h += '<div class="msg">Run the program to see its processes. Click a line number in the editor to set a breakpoint (a red dot); the program stops there, and this page shows every process, where it is and what it waits for.</div>';
  } else {
    h += "<h3>Status</h3><div class='msg " + (c === "err" ? "err" : c === "brk" ? "warn" : "") + "'>" + esc(t) + "</div>";
    if (ST.ps === "DEAD") {
      const bl = ST.processes.filter(p => p.state === "BLOCKED");
      h += '<div class="msg err"><b>Deadlock:</b> no process can continue. ' + bl.length + " process" + (bl.length === 1 ? " is" : "es are") +
           " blocked, each waiting for something (a message from a stream, a join, a lock) that no running process will provide. Look at the lines below: usually a recv with no matching send, or processes waiting for each other in a cycle. <a href='#' onclick='showHelp(\"runtime\",\"DEAD\");return false'>More</a></div>";
    }
    if (/CHK/.test(ST.ps)) h += '<div class="msg err">' + esc(HALTS[ST.ps] || ST.ps) + " at line " + ST.line + ". <a href='#' onclick='showHelp(\"runtime\",\"" + ST.ps + "\");return false'>What does this mean?</a></div>";
    h += "<h3>Processes (" + ST.processes.length + ")</h3>";
    if (ST.processes.length) {
      h += '<table class="t"><caption class="sr">Live processes</caption><tr><th>Process</th><th>Function</th><th>Line</th><th>State</th><th>Processor</th><th>Time</th></tr>';
      for (const p of ST.processes.slice(0, 400))
        h += '<tr class="' + (p.pid === ST.pid && ST.ps === "BREAK" ? "cur" : "") + '"><td>' + p.pid + "</td><td>" + esc(p.fn) + '</td><td class="l"><a href="#" aria-label="show line ' + p.line + ' in the editor" onclick="selProc=' + p.line + ';gotoLine(' + p.line + ');drawEditor();return false">' + p.line +
             '</a></td><td><span class="st"><i style="background:' + (SCOL[p.state] || "var(--faint)") + '"></i>' + p.state + "</span></td><td>" + p.proc + "</td><td>" + Math.round(p.time) + "</td></tr>";
      h += "</table>";
      if (ST.processes.length > 400) h += '<div class="muted">first 400 shown</div>';
      if (ST.ps === "BREAK") h += '<div class="muted" style="margin-top:6px">Step follows process ' + ST.pid + '. To follow another one, type <code>STEP PROCESS n</code> in the console.</div>';
    } else h += '<div class="muted">no live processes</div>';
  }
  h += "<h3>Watch</h3>";
  h += '<div class="watch"><input id="wIn" aria-label="variable to watch" placeholder="variable, e.g. sum or a[0:9] or 3 x (process 3)"><button class="btn" id="wAdd">Add</button></div>';
  h += '<div class="muted" style="font-size:12px">Shown whenever the program stops. A plain name is looked up in the stopped process; <code>n name</code> looks in process n. Arrays: <code>a[2:5]</code>.</div>';
  for (let i = 0; i < WATCH.length; i++)
    h += '<div class="wv"><div class="wh"><span>' + esc(WATCH[i].expr) + '</span><button class="x" onclick="WATCH.splice(' + i + ',1);saveWatch();renderDebug()" title="remove" aria-label="stop watching ' + esc(WATCH[i].expr) + '">\u2715</button></div><pre>' + esc(WATCH[i].text || "(run to a breakpoint)") + "</pre></div>";
  h += "<h3>Breakpoints</h3>";
  h += BPS.size ? "<div>" + [...BPS].sort((a, b) => a - b).map(l => '<a href="#" onclick="gotoLine(' + l + ');return false">line ' + l + "</a>").join(", ") +
       ' &nbsp; <a href="#" onclick="BPS.clear();dr)CSTARPAGE",
R"CSTARPAGE(awEditor();syncBreaks();renderDebug();return false">clear all</a></div>' : '<div class="muted">none: click a line number in the editor</div>';
  D.innerHTML = h;
  const W = $("wIn");
  const add = () => { const v = W.value.trim(); if (!v) return; WATCH.push({expr: v, text: ""}); saveWatch(); renderDebug(); if (ST.ps === "BREAK") refreshWatches(); };
  $("wAdd").onclick = add; W.onkeydown = e => { if (e.key === "Enter") add(); };
}
function saveWatch() { localStorage.setItem("cstar.watch", JSON.stringify(WATCH.map(w => w.expr))); }
let watching = false;
async function refreshWatches() {
  if (watching || !WATCH.length) return;
  watching = true;
  for (const w of WATCH) {
    let m = /^\s*(?:(\d+)\s+)?([A-Za-z_][\w.\->\[\]]*?)\s*(?:\[(\d+)\s*:\s*(\d+)\])?\s*$/.exec(w.expr);
    if (!m) { w.text = "write a name, e.g. x, a[0:9] or 3 x"; continue; }
    const pid = m[1] !== undefined ? m[1] : (ST.pid >= 0 ? ST.pid : 0);
    const range = m[3] !== undefined ? m[3] + ":" + m[4] : "";
    // WRITE process variable; for an array the simulator then asks for the index range
    const r = await cmd(["WRITE " + pid + " " + m[2], range], true, 1);
    w.text = r.out.replace(/Index Range: ?/, "").replace(/^\n+|\n+$/g, "");
  }
  watching = false;
  renderDebug();
}

/* ------------------------------------------------------------ profile pane */
let profDirty = true;
const RAMP = ["#cce3fd","#b6d5f8","#9dc8f7","#84b9f3","#6aabf1","#519ced","#338ced","#257de0","#2370cd","#1b64be","#1757ac","#0f4a96","#0e3d7e"];
function rampColor(u) { return RAMP[Math.min(RAMP.length - 1, Math.max(0, Math.round(u * (RAMP.length - 1))))]; }
function css(v) { return getComputedStyle(document.documentElement).getPropertyValue(v).trim(); }
function fmt(x, d = 0) { return x === undefined || x === null || isNaN(x) ? "-" : Number(x).toLocaleString(undefined, {maximumFractionDigits: d, minimumFractionDigits: d}); }
function renderProfile() {
  if (!profDirty || !$("profPane").classList.contains("on")) return;
  profDirty = false;
  const P = $("prof");
  const ran = ST.ran && ST.ps !== "NONE";
  const sp = ran && ST.ptime > 0 ? ST.seqtime / ST.ptime : NaN;
  const eff = ran && ST.procsUsed > 0 ? sp / ST.procsUsed : NaN;
  let h = "<h3>Performance" + (ST.ps === "BREAK" ? " so far" : "") + "</h3><div class='tiles'>";
  h += tile("Parallel time", fmt(ran ? ST.ptime : NaN), "simulated time units");
  h += tile("Sequential time", fmt(ran ? ST.seqtime : NaN), "the same work on one processor");
  h += tile("Speedup", fmt(sp, 2), "sequential \u00f7 parallel");
  h += tile("Processors used", fmt(ran ? ST.procsUsed : NaN), "of " + fmt(ST.nproc) + " in the ARCHITECTURE");
  h += tile("Efficiency", isNaN(eff) ? "-" : fmt(eff * 100) + "%", "speedup \u00f7 processors");
  h += "</div>";
  if (!isNaN(sp) && ST.procsUsed > 1) {
    const f = sp > 1 ? (ST.procsUsed / sp - 1) / (ST.procsUsed - 1) : 1;  // Amdahl: S = 1/(f + (1-f)/p)
    h += '<div class="muted" style="margin-top:6px;font-size:12.5px">Amdahl\'s law with p = ' + ST.procsUsed + ': this speedup is what a program gets when about <b>' + fmt(Math.max(0, Math.min(1, f)) * 100, 1) +
         "%</b> of its work is sequential (or lost to waiting and communication). <a href='#' onclick='showHelp(\"perf\");return false'>Why?</a></div>";
  }
  h += "<h3>Utilization over time (a row per processor)</h3>";
  if (!PROF.length) {
    h += '<div class="msg">' + ($("cProf").checked ? "Run the program: each column will show, for every processor, how busy it was in one interval of " + (+$("nStep").value || 100) + " time units."
          : "Turn on <b>Profile</b> in the toolbar and run the program. Each column then shows, for every processor, how busy it was in one time interval: you see when the program is parallel, when it is sequential and which processors wait.") + "</div>";
  } else {
    h += '<div class="chartbox"><canvas id="heat"></canvas><div class="legend"><span>idle</span><span class="ramp" style="background:linear-gradient(90deg,' + RAMP.join(",") + ')"></span><span>busy all the interval</span>' +
         '<span style="margin-left:12px;display:inline-block;width:12px;height:10px;background:' + css("--never") + ';border:1px solid ' + css("--line") + '"></span><span>not used yet</span></div></div>';
    h += "<h3>Busy processors over time</h3><div class='chartbox'><canvas id='busy'></canvas></div>";
  }
  h += "<h3>Utilization of each processor since the start</h3>";
  if (ran && ST.util.length) h += "<div class='chartbox'><canvas id='util'></canvas></div>";
  else h += '<div class="muted">after a run (the UTILIZATION command)</div>';
  P.innerHTML = h;
  if (PROF.length) { drawHeat(); drawBusy(); }
  if (ran && ST.util.length) drawUtil();
  chartText(ran);
}
/* Text alternatives for the charts: a short description that screen readers read for each
   chart (aria-label), and the numbers behind it in a table under a "Show the numbers" switch. */
function dataTable(caption, heads, rows) {
  return '<details class="data"><summary>Show the numbers: ' + caption + '</summary><table class="t" tabindex="0"><caption class="sr">' + caption + '</caption><tr>' +
    heads.map(x => '<th scope="col">' + x + "</th>").join("") + "</tr>" + rows.map(r => "<tr>" + r.map(x => "<td>" + x + "</td>").join("") + "</tr>").join("") + "</table></details>";
}
function chartText(ran) {
  const after = (id, html) => { const c = $(id); if (c) c.parentElement.insertAdjacentHTML("afterend", html); };
  if (PROF.length) {
    const rows = Math.max(1, ...PROF.map(r => r.u.length)), first = PROF[0].first;
    const busy = PROF.map(r => r.u.reduce((a, u) => a + (u > 0 ? u : 0), 0));
    const peak = Math.max(...busy), avg = busy.reduce((a, b) => a + b, 0) / busy.length;
    const heat = $("heat"); heat.setAttribute("role", "img");
    heat.setAttribute("aria-label", "Heat map of processor utilization: " + rows + " processors (" + first + " to " + (first + rows - 1) + ") by " + PROF.length +
      " time intervals of " + PROF[0].step + " units. On average " + fmt(avg, 1) + " processors are busy, at most " + fmt(peak, 1) + ". The numbers are in the tables below.");
    const perProc = [];
    for (let r = 0; r < rows; r++) { let s = 0, n = 0; for (const c of PROF) { const u = c.u[r] ?? -1; if (u >= 0) { s += u; n++; } } perProc.push([first + r, n ? fmt(s / n * 100) + "%" : "not used"]); }
    after("heat", dataTable("average utilization of each processor over the profiled intervals", ["Processor", "Average busy"], perProc.slice(0, 1024)));
    const bz = $("busy"); bz.setAttribute("role", "img");
    bz.setAttribute("aria-label", "Line chart of the number of busy processors over time: average " + fmt(avg, 1) + ", peak " + fmt(peak, 1) + " at time " + fmt(PROF[busy.indexOf(peak)].t) + ".");
    after("busy", dataTable("busy processors in each interval", ["Time from", "Busy processors"], PROF.slice(0, 2000).map((r, i) => [fmt(r.t), fmt(busy[i], 1)])));
  }
  if (ran && ST.util.length && $("util")) {
    const U = ST.util, lo = U.reduce((a, b) => b[1] < a[1] ? b : a), hi = U.reduce((a, b) => b[1] > a[1] ? b : a);
    const ut = $("util"); ut.setAttribute("role", "img");
    ut.setAttribute("aria-label", "Bar chart of the utilization of " + U.length + " processors since the start: lowest processor " + lo[0] + " at " + lo[1] + "%, highest processor " + hi[0] + " at " + hi[1] + "%.");
    after("util", dataTable("utilization of each processor since the start", ["Processor", "Busy"], U.slice(0, 1024).map(([p, u]) => [p, u + "%"])));
  }
}
function tile(k, v, s) { return '<div class="tile"><div class="k">' + k + '</div><div class="v">' + v + '</div><div class="s">' + s + "</div></div>"; }
function setupCanvas(cv, hpx) {
  const w = cv.parentElement.clientWidth - 16, dpr = window.devicePixelRatio || 1;
  cv.width = w * dpr; cv.height = hpx * dpr; cv.style.height = hpx + "px";
  const g = cv.getContext("2d"); g.scale(dpr, dpr); g.font = "11px system-ui, sans-serif"; return [g, w];
}
function hover(cv, fn) {
  cv.onmousemove = e => { const r = cv.getBoundingClientRect(), z = r.width / (cv.clientWidth || r.width);   // z: the text-size zoom
    const t = fn((e.clientX - r.left) / z, (e.clientY - r.top) / z); const T = $("tip");
    if (!t) { T.style.display = "none"; return; } T.innerHTML = t; T.style.display = "block"; T.style.left = (e.clientX + 14) + "px"; T.style.top = (e.clientY + 12) + "px"; };
  cv.onmouseleave = () => $("tip").style.display = "none";
}
function drawHeat() {
  const cv = $("heat"), rows = Math.max(1, ...PROF.map(r => r.u.length)), first = PROF[0].first;
  const cell = Math.max(2, Math.min(14, Math.floor(360 / rows)));
  const [g, w] = setupCanvas(cv, rows * cell + 32);
  const left = 36, cols = PROF.length, cw = Math.max(1, (w - left - 4) / cols);
  const ink = css("--muted"), never = css("--never");
  for (let c = 0; c < cols; c++) for (let r = 0; r < rows; r++) {
    const u = PROF[c].u[r] ?? -1;
    g.fillStyle = u < 0 ? never : rampColor(u);
    g.fillRect(left + c * cw, r * cell, Math.max(1, cw - (cw > 4 ? 1 : 0)), cell - (cell > 4 ? 1 : 0));
  }
  g.fillStyle = ink; g.textAlign = "right"; g.textBaseline = "middle";
  const every = Math.ceil(12 / cell);
  for (let r = 0; r < rows; r += every) g.fillText(first + r, left - 4, r * cell + cell / 2);
  g.textAlign = "center"; g.textBaseline = "top";
  const ticks = Math.min(6, cols);
  for (let k = 0; k <= ticks; k++) { const c = Math.min(cols - 1, Math.round(k * (cols - 1) / Math.max(1, ticks)));
    g.fillText(fmt(PROF[c].t), left + c * cw + cw / 2, rows * cell + 6); }
  g.textAlign = "right"; g.fillText("time \u2192", w, rows * cell + 16);
  hover(cv, (x, y) => { const c = Math.floor((x - left) / cw), r = Math.floor(y / cell);
    if (c < 0 || c >= cols || r < 0 || r >= rows) return null; const u = PROF[c].u[r] ?? -1;
    return "processor <b>" + (first + r) + "</b>, time " + fmt(PROF[c].t) + "\u2013" + fmt(PROF[c].t + PROF[c].step) + ": " + (u < 0 ? "not used yet" : "<b>" + Math.round(u * 100) + "%</b> busy"); });
}
function drawBusy() {
  const cv = $("busy"), H = 130;
  const [g, w] = setupCanvas(cv, H);
  const left = 36, bottom = H - 18, cols = PROF.length;
  const vals = PROF.map(r => r.u.reduce((a, u) => a + (u > 0 ? u : 0), 0));
  const max = Math.max(1, ...vals), cw = (w - left - 4) / Math.max(1, cols - 1);
  g.strokeStyle = css("--line"); g.lineWidth = 1; g.fillStyle = css("--muted"); g.textAlign = "right"; g.textBaseline = "middle";
  for (const v of [0, max / 2, max]) { const y = bottom - v / max * (bottom - 6); g.beginPath(); g.moveTo(left, y); g.lineTo(w, y); g.stroke(); g.fillText(fmt(v, v < 10 && v % 1 ? 1 : 0), left - 4, y); }
  g.strokeStyle = css("--accent"); g.lineWidth = 2; g.beginPath();
  vals.forEach((v, i) => { const x = left + i * cw, y = bottom - v / max * (bottom - 6); i ? g.lineTo(x, y) : g.moveTo(x, y); }); g.stroke();
  g.fillStyle = css("--muted"); g.textAlign = "center"; g.textBaseline = "top";
  g.fillText("time \u2192", left + (w - left) / 2, bottom + 4);
  hover(cv, (x) => { const i = Math.round((x - left) / cw); if (i < 0 || i >= cols) return null;
    return "time " + fmt(PROF[i].t) + ": on average <b>" + fmt(vals[i], 1) + "</b> processors busy"; });
}
function drawUtil() {
  const cv = $("util"), U = ST.util.slice(0, 1024), H = 150;
  const [g, w] = setupCanvas(cv, H);
  const left = 36, bottom = H - 18, n = U.length, bw = Math.min(48, (w - left - 4) / n);
  g.strokeStyle = css("--line"); g.fillStyle = css("--muted"); g.textAlign = "right"; g.textBaseline = "middle";
  for (const v of [0, 50, 100]) { const y = bottom - v / 100 * (bottom - 6); g.beginPath(); g.moveTo(left, y); g.lineTo(w, y); g.stroke(); g.fillText(v + "%", left - 4, y); }
  g.fillStyle = css("--accent");
  U.forEach(([p, u], i) => { const hh = u / 100 * (bottom - 6); g.fillRect(left + i * bw + (bw > 6 ? 1 : 0), bottom - hh, Math.max(1, bw - (bw > 6 ? 2 : 0)), hh); });
  g.fillStyle = css("--muted"); g.textAlign = "center"; g.textBaseline = "top";
  const every = Math.ceil(n / 16);
  U.forEach(([p], i) => { if (i % every === 0) g.fillText(p, left + i * bw + bw / 2, bottom + 4); });
  hover(cv, (x) => { const i = Math.floor((x - left) / bw); if (i < 0 || i >= n) return null; return "processor <b>" + U[i][0] + "</b>: busy <b>" + U[i][1] + "%</b> of the time"; });
}
setInterval(renderProfile, 400);
window.addEventListener("resize", () => { profDirty = true; });

/* ------------------------------------------------------------ tabs, splitter, keys */
function showTab(id, focus) {
  document.querySelectorAll(".tab").forEach(t => { const on = t.dataset.p === id; t.classList.toggle("on", on);
    t.setAttribute("aria-selected", on ? "true" : "false"); t.tabIndex = on ? 0 : -1; if (on && focus) t.focus(); });
  document.querySelectorAll(".pane").forEach(p => p.classList.toggle("on", p.id === id));
  if (id === "profPane") { profDirty = true; renderProfile(); }
  if (id === "debugPane") renderDebug();
}
document.querySelectorAll(".tab").forEach(t => { t.onclick = () => showTab(t.dataset.p);
  t.onkeydown = e => { const T = [...document.querySelectorAll(".tab")], i = T.indexOf(t);
    const j = e.key === "ArrowRight" ? (i + 1) % T.length : e.key === "ArrowLeft" ? (i + T.length - 1) % T.length : e.key === "Home" ? 0 : e.key === "End" ? T.length - 1 : -1;
    if (j >= 0) { e.preventDefault(); showTab(T[j].dataset.p, true); } }; });
/* Text size: normal, large, larger (kept between visits) */
const SIZES = [1, 1.2, 1.4];
function setTextSize(i) { i = ((i % SIZES.length) + SIZES.length) % SIZES.length; localStorage.setItem("cstar.textsize", i);
  document.documentElement.style.zoom = SIZES[i]; profDirty = true; say("Text size " + ["normal", "large", "larger"][i]); }
let textSize = +(localStorage.getItem("cstar.textsize") || 0);
if (textSize) document.documentElement.style.zoom = SIZES[textSize] || 1;
$("bText").onclick = () => setTextSize(++textSize);
/* say(): a short message for screen readers (an assertive live r)CSTARPAGE",
R"CSTARPAGE(egion) */
function say(t) { const A = $("announce"); A.textContent = ""; setTimeout(() => A.textContent = t, 30); }
$("bHelp").onclick = () => showHelp();
{ let drag = false;
  $("split").onmousedown = () => { drag = true; document.body.style.userSelect = "none"; };
  window.addEventListener("mouseup", () => { drag = false; document.body.style.userSelect = ""; });
  window.addEventListener("mousemove", e => { if (!drag) return; const f = Math.min(.8, Math.max(.2, e.clientX / innerWidth));
    document.querySelector("main").style.gridTemplateColumns = f + "fr 6px " + (1 - f) + "fr"; profDirty = true; }); }
window.addEventListener("keydown", e => {
  const k = e.key;
  if ((e.ctrlKey || e.metaKey) && k.toLowerCase() === "s") { e.preventDefault(); save(); }
  else if ((e.ctrlKey || e.metaKey) && k.toLowerCase() === "o") { e.preventDefault(); $("bOpen").click(); }
  else if ((e.ctrlKey || e.metaKey) && k.toLowerCase() === "b") { e.preventDefault(); if (!$("bCompile").disabled) compile(); }
  else if (k === "F5" && e.shiftKey) { e.preventDefault(); $("bStop").click(); }
  else if (k === "F5") { e.preventDefault(); if (ST.ps === "BREAK" && !running) $("bCont").click(); else if (!$("bRun").disabled) run(); }
  else if (k === "F8") { e.preventDefault(); $("bCont").click(); }
  else if (k === "F10") { e.preventDefault(); $("bStep").click(); }
  else if (k === "F9") { e.preventDefault(); toggleBreak(caretLine()); }
  else if (k === "F1") { e.preventDefault(); showHelp(); }
  else if (e.altKey && !e.ctrlKey && /^Digit[1-4]$/.test(e.code)) { e.preventDefault(); showTab(["consolePane", "debugPane", "profPane", "helpPane"][+e.code.slice(5) - 1], true); }
  else if ((e.ctrlKey || e.metaKey) && e.altKey && (k === "=" || k === "+" || e.code === "Equal")) { e.preventDefault(); setTextSize(++textSize); }
});

/* ------------------------------------------------------------ help */
const ERRNAMES = {0:"Undefined Identifier",1:"Multiple Definitions",2:"Identifier Expected",3:"{",4:")",5:":",6:"Syntax Error",7:"}",8:"Expression Error",9:"(",
10:"Identifier or Struct",11:"Stream Error",12:"]",13:"Pointer Expected",14:";",15:"Lock Variable required",16:"Pointer Required",17:"Boolean Required",18:"Forall Index Type",19:"Wrong Type",
21:"Number too big",22:"Improper Termination",23:"Type error after Switch",24:"Illegal character",25:"Invalid constant defn",26:"Index Type Mismatch",27:"Illegal Index Bound",28:"Not an Array",29:"Type Identifier Expected",
30:"Undefined Type Identifier",31:"Not a Structure",32:"Boolean Type Required",33:"Expression Type",34:"Integer Type Required",35:"Types",36:"Parameter Type",37:"Variable Identifier",38:"String Empty",39:"Number of Parameters",
40:"Type Error",41:"Architecture Invalid Here",42:"Topology Not Found",43:"Type Error",44:"Variable or Constant",45:"Integer Required",46:"Types Incompatible (=)",47:"Struct Type Error",48:"Parameter Type",49:"Storage Overflow",
50:"Constant Expected",51:"=",53:"While Expected",54:"Do Expected",55:"To Expected",99:"No Main Parameters Needed",100:"No Main Function",101:"Function Body",102:"Program Start Error",103:"Stream",104:"}",105:"Parameter Type Error",
106:"{",107:"Identifier",108:"Struct Type Expected",109:"Component Declaration",110:"Increment Error",111:"Decrement Error",112:"Pointer Expected",113:"Pointer Arithmetic",114:"Assignment Error",115:"Improper Type",
116:"Parameter Error",117:"Array Parameter",118:"Return Type",119:"Function Return Type",120:"Pointer Required",121:"Type Cast",122:"Function within Function",123:"Statement Start",124:"Case Expected",125:"Case End",
126:"Integer Required",127:"@",128:"<<",129:">>",130:"'",131:"Input Expression Invalid",132:"\\",133:"Invalid Cout Method",134:"Integer Required",135:",",136:"Initializer Not Allowed",137:"Array Type",138:"Initializer Type",
139:"Too Many Values",140:"Stream Type Expected",141:"Types Incompatible",142:"Recv Parameter Invalid",143:"Stream Error",144:"Shared Memory Not Allowed",145:"MPI Error",146:"MPI Mode Required",147:"Communicator Type",
148:"MPI Parameter Type",149:"File Error",150:"Include File Error",151:"Improper Use of Void",152:"Function Prototype Mismatch",153:"Prototype Duplication",154:"No Union Type Allowed",155:"No Enumeration Allowed",
156:"No Bitwise Ops Allowed",157:"CUDA Kernel Launch",158:"CUDA Built-in Variable"};
// Explanations written for CS610 (what usually causes the error and what to check).
const ERRHELP = {
0:"A name is used but never declared, or declared later in the file or inside another function. Check the spelling (C* names do not distinguish upper and lower case, so x and X are the same name) and declare it before use.",
1:"The same name is declared twice in one scope, for example a variable and a function with one name. Remember that upper and lower case are the same in C*: block and BLOCK clash.",
2:"The compiler needs a name here, for example after a type in a declaration or after struct.",
3:"A { is missing, for example at the start of a function body or after a forall ... do header.",
4:"A ) is missing: count the parentheses of the expression or the call.",
5:"A : is missing, usually after a case label or in the ? : operator.",
6:"The symbol at the ^ cannot appear here. Look at the end of the previous line too: a missing ; or ) often shows up one token later.",
7:"A } is missing: a block, function or struct is not closed.",
8:"The expression is malformed: an operator without an operand, two operands without an operator, or an unsupported operator.",
9:"A ( is missing, for example after if, while, switch or a function name.",
10:"A type definition (typedef) must start with a name or struct.",
11:"A stream is used in a way streams do not allow: a stream declared inside a stream, a stream indexed as an array, or a field selected from a stream. Streams are only used through send and recv.",
12:"A ] is missing in an array index or declaration.",
13:"Only a pointer variable can follow this * (it reads what the pointer points to).",
14:"A ; is missing. The ^ usually points at the start of the next statement, so look at the end of the line above.",
15:"Lock and Unlock need a spinlock variable (declared as spinlock L;).",
16:"delete (or free) needs a pointer variable.",
17:"The condition must be a true/false (boolean) expression.",
18:"The index of a forall must be an int, char or boolean variable.",
19:"The bounds of a forall must have the same type as its index variable.",
21:"The number has too many digits or its exponent is too large.",
22:"The program does not end properly: there is text after the last function, or a } is missing or extra.",
23:"switch needs an int, char or boolean expression.",
24:"This character cannot appear here (for example a character C* does not use, or a stray symbol).",
25:"A const must be given a literal value or a constant declared before it.",
26:"The index does not have the type of the array's index.",
27:"An array bound is wrong: missing, negative, not an integer, or too large.",
28:"Only arrays can be indexed with [ ].",
29:"A type name is needed here.",
30:"This type name has not been defined (yet).",
31:"A field (.name or ->name) is selected from something that is not a struct.",
32:"&&, || and ! need boolean operands.",
33:"The expression has the wrong type for this place.",
34:"% and duration need integer values.",
35:"Only values of the same type can be compared (int and float may be mixed).",
36:"An argument of the call does not have the type of the function's parameter.",
37:"A variable name is needed here.",
38:"An empty string \"\" is not allowed here.",
39:"The call has more or fewer arguments than the function's definition.",
40:"cin can only read int, float or char variables.",
41:"ARCHITECTURE is in the wrong place: it must be the very first line of the program, before the #include lines. (The compiler stops at this error and the simulator restarts.)",
42:"After ARCHITECTURE the compiler expects a topology: SHARED, FULLCONNECT, HYPERCUBE, LINE, MESH2, MESH3, RING, TORUS (or GPU).",
43:"The numbers in an ARCHITECTURE declaration must be positive integers (or constants).",
44:"A variable or constant name is needed here.",
45:"grouping (in forall ... grouping g) needs an integer expression.",
46:"The two sides of the assignment have incompatible types, for example an int assigned a pointer or a struct.",
47:"The struct types do not match.",
48:"A built-in function was given an argument of the wrong type.",
49:"The global variables need more memory than the simulator has. Make the global arrays smaller, or allocate them with malloc.",
50:"A constant is needed here.",
51:"An = is missing.",
53:"do ... needs while ( ... ) at its end.",
54:"The forall header needs do: forall i = 1 to n do { ... }.",
55:"The forall header needs to: forall i = first to last do.",
99:"main takes no parameters in C*: write main().",
100:"The program has no main function.",
101:"The function body does not start properly (a { is expected).",
102:"The program does not start properly: it starts with ARCHITECTURE (optional, the very first line), then the #include lines, then declarations and functions.",
103:"A stream is needed here.",
104:"A } is missing.",
105:"A parameter's type is written incorrectly.",
106:"A { is missing.",
107:"A declaration must start with a type, struct or void.",
108:"A struct type name is needed here.",
109:"A field declaration is expected inside the struct.",
110:"++ can only be applied to a variable.",
111:"-- can only be applied to a variable.",
112:"A pointer is needed here.",
113:"This pointer arithmetic is not allowed (only pointer + or - integer).",
114:"The left side of = cannot be assigned (for example a constant, a function call or an expression).",
115:"& (address of) cannot be applied to this.",
116:"A stream or array parameter is declared wrongly.",
117:"An array pointer parameter cannot be passed by value.",
118:"return gives a value of the wrong type for this function.",
119:"A function cannot return this type.",
120:"delete needs a pointer variable.",
121:"The type cast is written wrongly or is not allowed.",
122:"Functions cannot be defined inside other functions. Check for a missing } that leaves the previous function open.",
123:"A statement cannot start with this symbol. Note the macOS rule of CS610: declare the variables at the top of a function, not in the middle of a block.",
124:"case is expected inside switch.",
125:"The case does not end properly (missing : or break).",
126:"A processor number (after @) must be an integer.",
127:"An @ is expected (for example in fork (@p) or forall ... @ expr do).",
128:"<< is expected (cout << ...).",
129:">> is expected (cin >> ...).",
130:"A closing ' is missing in a character constant.",
131:"cin >> needs a variable.",
132:"This escape sequence (after \\) is not supported.",
133:"cout supports width(n) and precision(n) as methods.",
134:"cout.width and cout.precision need an integer.",
135:"A , is missing.",
136:"Streams, spinlocks and structs cannot have initial values in their declaration.",
137:"Only int, float, char or boolean arrays can have an initializer.",
138:"A value in the array initializer has the wrong type.",
139:"The initializer has more values than the array.",
140:"send and recv need a stream as their first argument.",
141:"The value sent or received does not match the stream's type.",
142:"recv needs a variable (where the value is stored) as its second argument.",
143:"Streams can only be used in send and recv.",
144:"MPI mode needs a multicomputer: use an ARCHITECTURE other than SHARED.",
145:"In MPI mode, streams, forall, fork and join are not allowed: processes communicate with MPI functions only.",
146:"MPI functions can only be used in MPI mode: tick MPI in the toolbar (the MPI ON command) and compile again.",
147:"An MPI communicator (MPI_Comm) is needed here.",
148:"An argument of an MPI function has the wrong type.",
149:"The file cannot be opened.",
150:"There is an error in an included file. The message below the line names the file, the line in it and the real error code.",
151:"void cannot be used here.",
152:"The function's definition does not match its prototype.",
153:"The function has two prototypes.",
154:"union is not supported in C*.",
155:"enum is not supported in C*.",
156:"Bitwise operators (& | ^ ~ << >> on integers) are not supported in C*.",
157:"<<< >>> launches a __global__ kernel: the function is not a kernel, or the launch sizes are wrong (blocks, threads per block <= 1024).",
158:"A CUDA built-in (threadIdx, blockIdx, blockDim, gridDim) is used outside a kernel, or __shared__ is used outside a kernel function."};
function errName(c) { return ERRNAMES[c] || "error " + c; }
function errHelp(c) { return ERRHELP[c] || "See Appendix D of the textbook."; }
function errPage(c) { return c <= 5 ? 557 : c <= 17 ? 558 : c <= 28 ? 559 : c <= 40 ? 560 : c <= 51 ? 561 : c <= 108 ? 562 : c <= 121 ? 563 : c <= 134 ? 564 : c <= 147 ? 565 : 566; }
const HALTS = {DIVCHK:"division by 0",INXCHK:"invalid index",STKCHK:"stack overflow",LINCHK:"too much output",LNGCHK:"line too long",REDCHK:"reading past the end of the input",
  DATACHK:"improper data during read",CHANCHK:"too many streams",BUFCHK:"stream buffer overflow",PROCCHK:"too many processes",CPUCHK:"invalid processor number",REFCHK:"pointer error",
  CASCHK:"undefined case",CHRCHK:"invalid character",STORCHK:"storage overflow",GRPCHK:"illegal group size",REMCHK:"reference to a nonlocal variable",LOCKCHK:"spinlock on a multicomputer",
  MPIINITCHK:"MPI_Init not called",MPIFINCHK:"MPI_Finalize not called",MPIPARCHK:"invalid MPI parameter",MPITYPECHK:"MPI type mismatch",MPICNTCHK:"too many values in an MPI message",
  MPIGRPCHK:"mismatched MPI group calls",FUNCCHK:"function not defined",CARTOVR:"too many Cartesian topologies",STRCHK:"invalid string",USERSTOP:"exit/abort called",OVRCHK:"floating-point overflow",
  CUDACHK:"CUDA error",INTCHK:"integer too large",DEAD:"deadlock"};
const HALTHEL)CSTARPAGE",
R"CSTARPAGE(P = {
DIVCHK:"An integer or float was divided by 0 (or % 0). Check the divisor, often a count that is 0 for some process.",
INXCHK:"An array index is outside the declared bounds. In a forall, check the first and last values of the index; in neighbour exchanges, check the edges (i-1 at i = 0, i+1 at the end).",
STKCHK:"A process ran out of stack: usually recursion that does not stop, or very large local arrays. Make local arrays global or allocate them with malloc.",
INTCHK:"An integer result is too large for an int.",
LINCHK:"The program printed too much (often an endless loop around cout).",
LNGCHK:"An output line is too long: add endl.",
REDCHK:"cin tried to read after the end of the input. Type the input in the console line while the program runs, or give an INPUT file.",
DATACHK:"cin found text where it expected a number.",
CHANCHK:"Too many streams exist at once.",
BUFCHK:"Too many messages are waiting in a stream: some process sends much faster than the receiver reads, or nobody receives.",
PROCCHK:"Too many processes at once: a forall or fork inside a loop creates more processes than the simulator allows. Use grouping, or fewer processes.",
CPUCHK:"A processor number (after @) is outside the ARCHITECTURE: processors are numbered 0 to p-1.",
REFCHK:"A pointer does not point to valid memory: not allocated, already freed, or outside an array. On a multicomputer it can also be a pointer into another processor's memory.",
CASCHK:"switch got a value that has no case and there is no default.",
CHRCHK:"A character value is outside the allowed range.",
STORCHK:"The simulated memory is full: arrays too large or too many processes with large local variables.",
GRPCHK:"The grouping size of a forall is not valid (it must be at least 1).",
REMCHK:"On a multicomputer each processor has its own memory. A process used a variable that lives on another processor. Pass the value in a message (send/recv) instead, or create the variable in the process that uses it. See textbook ch. 8.",
LOCKCHK:"Spinlocks need shared memory: on a multicomputer use messages instead.",
MPIINITCHK:"Call MPI_Init before any other MPI function.",
MPIFINCHK:"Call MPI_Finalize at the end of main in every process.",
MPIPARCHK:"An MPI call has an invalid argument, such as a rank outside the communicator or a negative count.",
MPITYPECHK:"The MPI datatype of a call does not match the buffer.",
MPICNTCHK:"The received message has more values than the receive buffer allows.",
MPIGRPCHK:"Processes called different collective operations (for example one calls MPI_Bcast while another calls MPI_Reduce): every process must make the same collective calls in the same order.",
FUNCCHK:"A function that is declared (prototype) is called but never defined.",
USERSTOP:"The program called exit or abort.",
OVRCHK:"A floating-point result is too large.",
CUDACHK:"A CUDA call failed: the message above says which (for example an out-of-range access in a kernel, or a bad launch).",
DEAD:"Deadlock: no process can continue. Every process that has not ended is waiting: in recv for a message that no one will send, in join for a child that waits itself, or for a lock. The Debug tab lists the processes and the line where each one waits. Typical causes: a missing send, sends and receives in a cycle (each process waits to receive before it sends), or a stream used by the wrong process. Note: a program that needs every processor of the ARCHITECTURE at once can also report a deadlock; leave a spare processor."};
function haltKey(t) { if (/DEADLOCK/.test(t)) return "DEAD"; for (const [k, v] of Object.entries({DIVISION:"DIVCHK",INDEX:"INXCHK",STACK:"STKCHK",POINTER:"REFCHK",NONLOCAL:"REMCHK",PROCESSES:"PROCCHK",PROCESSOR:"CPUCHK",BUFFER:"BUFCHK",STORAGE:"STORCHK",CUDA:"CUDACHK",MPI:"MPIPARCHK",SPINLOCK:"LOCKCHK",CASE:"CASCHK",PAST:"REDCHK",DATA:"DATACHK"})) if (t.includes(k)) return k === "MPI" ? haltMpi(t) : v; return ""; }
function haltMpi(t) { return /Init/.test(t) ? "MPIINITCHK" : /Finalize/.test(t) ? "MPIFINCHK" : /TYPE/.test(t) ? "MPITYPECHK" : /GROUP/.test(t) ? "MPIGRPCHK" : "MPIPARCHK"; }
const ref = (s, p) => '<div class="ref">Textbook: ' + s + ", PDF p. " + p + "</div>";
const HELP = [
 {id:"start", t:"Getting started", h:`<h2>Getting started</h2>
<p>This is the C* simulator with a graphical interface. The editor is on the left; the console, the debugger, the profile and this help are on the right.</p>
<ol><li><b>Open</b> a program (or <b>New</b>), edit it, and <b>Run</b> (<kbd>F5</kbd>). Run saves the file, compiles it if it changed, and runs it from the start.</li>
<li>Output appears in the <b>Console</b>. If the program reads input (<code>cin</code>), type it in the line at the bottom of the console while the program runs.</li>
<li>Compilation errors are marked in red in the editor; hover over the line number, or click the underlined <code>^code</code> in the console, for an explanation.</li>
<li>At the end of a run the simulator prints the sequential time, parallel time, speedup and the processors used. The <b>Profile</b> tab draws them.</li></ol>
<p>The console line also accepts every command of the text interface (<code>WRITE</code>, <code>STATUS</code>, <code>UTILIZATION</code>, <code>TIME</code>, <code>VIEW</code>, ...): see <a href="#" data-h="commands">Commands</a>.</p>
<p>The GUI runs only on this computer: the address the <code>cstar --gui</code> window printed contains a secret key. Keep that window open; <b>Quit</b> ends both.</p>
${ref("Appendix C.1 Getting started", 512)}`},
 {id:"debug", t:"Debugging", h:`<h2>Debugging a parallel program</h2>
<h4>Breakpoints</h4><p>Click a line number (or press <kbd>F9</kbd> on the line) to set a breakpoint: a red dot. Breakpoints can only be on lines that execute code; after compiling, those lines have a small grey dot, and a breakpoint on another line moves to the next executable line. A hollow dot is a breakpoint on a line that is not executable.</p>
<p>When <i>any</i> process reaches a breakpoint, the whole simulated computer stops: the line is highlighted in yellow and the Debug tab shows every process.</p>
<h4>Continue, Step, Stop</h4>
<table><tr><td><b>Continue</b> <kbd>F8</kbd></td><td>run on to the next breakpoint (CONTINUE)</td></tr>
<tr><td><b>Step</b> <kbd>F10</kbd></td><td>let the stopped process run to its next source line while the other processes run on as well (STEP 1). To follow another process: <code>STEP PROCESS n</code> in the console.</td></tr>
<tr><td><b>Stop</b> <kbd>Shift+F5</kbd></td><td>stop a running program as at a breakpoint: useful for endless loops and to see a deadlock forming.</td></tr></table>
<h4>Processes</h4><p>The Debug tab lists each live process: its function, the line it is at, its state and its processor. Click a line to show it in the editor.</p>
<table><tr><td>RUNNING</td><td>executing on its processor</td></tr><tr><td>READY</td><td>could run, but waits for its processor (another process is using it)</td></tr>
<tr><td>BLOCKED</td><td>waits for a message (recv), a child (join), or a lock</td></tr><tr><td>DELAYED</td><td>in a duration or communication delay</td></tr><tr><td>SPINNING</td><td>busy-waiting for a spinlock</td></tr></table>
<h4>Watch</h4><p>Add variables to the Watch list; their values are shown each time the program stops. A plain name is looked up in the stopped process (its local variables, then the globals); <code>3 x</code> looks in process 3; <code>a[0:9]</code> shows part of an array. This is the WRITE command.</p>
<h4>Deadlock</h4><p>When all processes wait for each other, the run ends with a deadlock: the Debug tab lists the blocked processes and their lines. See <a href="#" data-h="runtime" data-k="DEAD">Run-time errors</a>.</p>
${ref("Appendix C.5 Setting breakpoints", 520)}${ref("C.6 Processes and processors", 521)}${ref("C.7 Stepping through a process", 525)}${ref("C.8 Writing and tracing variables", 526)}`},
 {id:"perf", t:"Profile and performance", h:`<h2>Profile and performance</h2>
<p>The simulator counts time in <i>time units</i> for every processor. At the end of a run it reports:</p>
<table><tr><td>Sequential time</td><td>the time the same work would take on one processor</td></tr><tr><td>Parallel time</td><td>the time the parallel run took (from start to the end of main)</td></tr>
<tr><td>Speedup</td><td>sequential time \u00f7 parallel time</td></tr><tr><td>Efficiency</td><td>speedup \u00f7 processors used: how much of the processors' time did useful work</td></tr></table>
<h4>The Profile switch</h4><p>Tick <b>Profile</b> in the toolbar before Run (the PROFILE command). The Profile tab then draws, for each time interval and each processor, how busy the processor was: dark blue = busy all the interval, light = mostly idle. Vertical light stripes are sequential phases (only one processor works); light rows are processors that wait, for messages or for the slowest process at a barrier or join. A smaller interval shows more detail.</p>
<h4>Amdahl's law</h4><p>If a fraction <i>f</i> of the work is sequential, the speedup on <i>p</i> processors is at most 1 / (f + (1 \u2212 f)/p): with f = 10%, even 1000 processors give less than 10. The Profile tab shows which <i>f</i> would explain the speedup you measured. Waiting and communication act like extra sequential work.</p>
<h4>Granularity</h4><p>Creating a process and sending a message cost time. If each process does very little work (fine granularity), that overhead dominates and the speedup drops: give each process a block of the data instead (grouping, or partitioning the data).</p>
<h4>Commands</h4><p><code>TIME</code> (since the start and since the last breakpoint), <code>UTILIZATION</code> (per processor), <code>ALARM t</code> (stop at time t), <code>VARIATION ON</code> (processors of different speeds).</p>
${ref("2.7 Amdahl's law", 83)}${ref("Appendix C.9 Program performance statistics", 534)}${ref("C.10 Program performance profile", 544)}`},
 {id:"commands", t:"Commands", h:`<h2>Simulator commands</h2><p>Type them in the console line (when it shows <code>command *</code>). Names can be abbreviated as shown.</p>
<table>
<tr><td><code>OPEN file</code> / <code>CLOSE</code></td><td>compile a program / close it (the GUI's Compile does both)</td></tr>
<tr><td><code>RUN</code> (R)</td><td>run from the start</td></tr><tr><td><code>CONTINUE</code> (C)</td><td>continue after a breakpoint</td></tr>
<tr><td><code>STEP n</code> (S), <code>STEP PROCESS p</code></td><td>run the stopped process n lines; choose which process to step</td></tr>
<tr><td><code>BREAK n</code> (B), <code>CLEAR BREAK n</code></td><td>set / remove a breakpoint at line n</td></tr>
<tr><td><code>WRITE p var</code> (W)</td><td>print a variable of process p (0: the main process)</td></tr>
<tr><td><code>TRACE p var</code> (T), <code>CLEAR TRACE m</code></td><td>stop whenever the variable is used</td></tr>
<tr><td><code>STATUS a:b</code></td><td>list the processes (the Debug tab shows the same)</td></tr>
<tr><td><code>STACK p</code>, <code>CODE a:b</code></td><td>show a process's stack, or the compiled instructions</td></tr>
<tr><td><code>TIME</code>, <code>UTILIZATION a:b</code> (U)</td><td>time and speedup; processor utilization</td></tr>
<tr><td><code>PROFILE a:b step</code> (P), <code>PROFILE OFF</code></td><td>profile processors a to b every step time units (the Profile switch)</td></tr>
<tr><td><code>ALARM t</code> (A), <code>ALARM OFF</code></td><td>stop the run at simulated time t</td></tr>
<tr><td><code>DELAY n</code>, <code>CONGESTION ON|OFF</code></td><td>multicomputer link delay; model busy links</td></tr>
<tr><td><code>VARIATION ON|OFF</code></td><td>processors run at different speeds</td></tr>
<tr><td><code>INPUT = file</code>, <code>OUTPUT = file</code></td><td>read cin from a file; write cout to a file</td></tr>
<tr><td><code>VIEW a:b</code> (V), <code>DISPLAY</code> (D)</td><td>show source lines; show the breakpoints and settings</td></tr>
<tr><td><code>MPI ON|OFF</code></td><td>MPI mode (the MPI box in the toolbar)</td></tr>
<tr><td><code>HELP</code> (H), <code>VERSION</code></td><td>the command list; the version</td></tr></table>
${ref("Appendix C.4 Overview of commands", 517)}${ref("C.14 Summary of commands", 554)}`},
 {id:"lang", t:"C* language", h:`<h2>C* in brief</h2><p>C* is a small C with parallel statements. A program may start with <code>ARCHITECTURE</code> (its very first line, before <code>#include</code>); the rest is C (int, float, char, boolean, arrays, pointers, structs, functions, cin/cout).</p>
<p class="ref">CS610 rule: declare variables at the top of a function (or globally), never inside a nested { } block: such programs crash on macOS.</p>
<h4>forall: data parallelism</h4><pre>forall i = 1 to n do {      /* n processes, one per i */
    a[i] = b[i] * 2;
}                            /* waits until all have ended */
forall i = 1 to n grouping 10 do { ... }   /* each process takes 10 values of i */
forall i = 0 to p - 1 @ i do { ... }       /* process i runs on processor i */</pre>${ref("2.1 Forall statements", 54)}
<h4>fork and join</h4><pre>fork (@2) worker(x);   /* start a process, here on processor 2 */
join;                  /* wait for one forked process to end */</pre>${ref("2.6 The fork operator", 78)}
<h4>Shared and local variables</h4><p>Variables declared in the process's function are local to it; globals are shared by all processes (on a shared-memory ARCHITECTURE).</p>${ref("2.5 Shared and local variables", 72)}
<h4>Streams: messages</h4><pre>int stream s;          /* a channel of ints; one stream per declaration */
int stream c[10];      /* an array of streams */
send(s, x);            /* never waits */
recv(s, y);            /* waits until a value arrives */</pre>${ref("4.1 Process communication streams", 122)}
<h4>Spinlocks</h4><pre>spinlock L;
Lock(L); count = count + 1; Unlock(L);</pre>${ref("5.2 Spinlocks", 157)}
<h4>ARCHITECTURE</h4><pre>ARCHITECTURE SHARED(16);      /* 16 processors, shared memory (the default))CSTARPAGE",
R"CSTARPAGE( */
ARCHITECTURE HYPERCUBE(4);    /* 16 processors, message passing */
ARCHITECTURE MESH2(4);  TORUS(4);  RING(8);  LINE(8);  FULLCONNECT(8);  MESH3(2);</pre>
<p>On a multicomputer each processor has its own memory: processes communicate only through streams (or MPI), and the time of a message depends on the distance between the processors.</p>${ref("Appendix C.11 Simulation of parallel architectures", 546)}${ref("7.2 Multicomputer topology", 236)}
<h4>Timing</h4><p><code>clock()</code> gives the process's simulated time; <code>seqoff;</code> ... <code>seqon;</code> leave the code between them out of the sequential time; <code>duration(n)</code> spends n time units.</p>
<h4>MPI</h4><p>Tick MPI (MPI ON) and use the MPI functions (MPI_Init, MPI_Comm_rank, MPI_Send, MPI_Recv, MPI_Bcast, MPI_Reduce, ...) on a multicomputer ARCHITECTURE.</p>${ref("Ch. 10 MPI standard library", 361)}${ref("Appendix C.12 MPI mode", 551)}
<h4>CUDA</h4><p>C* 2027 also runs CUDA kernels on a model of an NVIDIA Tesla T4: <code>__global__</code> functions, <code>kernel&lt;&lt;&lt;blocks, threads&gt;&gt;&gt;(...)</code>, <code>threadIdx</code>, <code>cudaMalloc</code>, <code>cudaMemcpy</code>, <code>__shared__</code>, <code>__syncthreads</code>, <code>gpu_trace(1)</code>. See the GPU tutorials and the CUDA labs.</p>
${ref("Appendix B C* language guide", 487)}`},
 {id:"errors", t:"Compile errors", h:""},
 {id:"runtime", t:"Run-time errors", h:""},
 {id:"keys", t:"Keyboard", h:`<h2>Keyboard</h2><table>
<tr><td><kbd>F5</kbd></td><td>Run (or Continue when stopped)</td></tr><tr><td><kbd>Shift+F5</kbd></td><td>Stop</td></tr>
<tr><td><kbd>F8</kbd></td><td>Continue</td></tr><tr><td><kbd>F10</kbd></td><td>Step</td></tr><tr><td><kbd>F9</kbd></td><td>breakpoint on the line of the cursor</td></tr>
<tr><td><kbd>Ctrl+S</kbd></td><td>Save</td></tr><tr><td><kbd>Ctrl+B</kbd></td><td>Compile</td></tr><tr><td><kbd>Ctrl+O</kbd></td><td>Open</td></tr><tr><td><kbd>F1</kbd></td><td>Help</td></tr>
<tr><td><kbd>\u2191</kbd> <kbd>\u2193</kbd></td><td>earlier commands, in the console line</td></tr>
<tr><td><kbd>Alt+1</kbd> \u2026 <kbd>Alt+4</kbd></td><td>Console, Debug, Profile, Help tab (on a Mac: <kbd>Option+1</kbd> \u2026)</td></tr>
<tr><td><kbd>\u2190</kbd> <kbd>\u2192</kbd></td><td>next / previous tab, when a tab has the focus</td></tr>
<tr><td><kbd>Ctrl+Alt+=</kbd></td><td>text size: normal, large, larger (also the <b>AA</b> button)</td></tr>
<tr><td><kbd>Tab</kbd> / <kbd>Shift+Tab</kbd></td><td>move between the controls. In the editor <kbd>Tab</kbd> indents: press <kbd>Esc</kbd> first to leave the editor with <kbd>Tab</kbd>.</td></tr></table>`},
 {id:"access", t:"Accessibility", h:`<h2>Accessibility</h2>
<p>Everything in the workbench can be done from the keyboard (see <a href="#" data-h="keys">Keyboard</a>): set a breakpoint with <kbd>F9</kbd> on the cursor's line instead of clicking a line number, and move between the tabs with <kbd>Alt+1</kbd> \u2026 <kbd>Alt+4</kbd>.</p>
<h4>Screen readers</h4><p>The tabs, buttons and fields have names. The status next to the toolbar (compiled, running, stopped at line n, finished) is announced when it changes, and the console is a log whose new lines are read out. Each chart in the Profile tab has a short description, and <b>Show the numbers</b> under it opens a table of the values it draws.</p>
<h4>Seeing the page</h4><p>The <b>AA</b> button (<kbd>Ctrl+Alt+=</kbd>) makes all text larger, in three steps; the browser's own zoom (<kbd>Ctrl +</kbd>, on a Mac <kbd>Cmd +</kbd>) works too. The page follows the computer's light or dark setting. In the heat map, busier means darker, so it reads without colour vision; the tables give the exact numbers.</p>
<h4>The text interface</h4><p>Everything is also available without the browser: run <code>cstar</code> in a terminal and type the commands of <a href="#" data-h="commands">Commands</a>. Its plain-text output works well with screen readers and braille displays.</p>`}
];
{ let h = "<h2>Compilation errors</h2><p>The compiler marks each error with <code>^</code> and a code under the line. A missing symbol is often reported at the start of the <i>next</i> symbol, so look at the end of the previous line too. Only the first error of a line is marked, and one error can cause others: fix the first one and compile again.</p><table>";
  for (const c of Object.keys(ERRNAMES).map(Number).sort((a, b) => a - b))
    h += '<tr id="h-e' + c + '"><td><b>' + c + "</b></td><td><b>" + esc(ERRNAMES[c]) + "</b><br>" + esc(errHelp(c)) + '<div class="ref">Appendix D, PDF p. ' + errPage(c) + "</div></td></tr>";
  HELP.find(x => x.id === "errors").h = h + "</table>" + ref("Appendix C.2 Compilation errors", 514);
  h = "<h2>Run-time errors</h2><p>A run stops with <code>*** HALT AT line IN PROCESS p BECAUSE OF ...</code>; the line is highlighted in the editor. Common causes:</p><table>";
  for (const k of Object.keys(HALTHELP)) h += '<tr id="h-' + k + '"><td><b>' + esc(HALTS[k] || k) + "</b></td><td>" + esc(HALTHELP[k]) + "</td></tr>";
  HELP.find(x => x.id === "runtime").h = h + "</table>"; }
let helpCur = "start";
function showHelp(id = helpCur, key) {
  helpCur = id; showTab("helpPane");
  const N = $("helpNav");
  if (!N.dataset.built) {
    N.dataset.built = 1;
    N.innerHTML = '<input id="hq" type="search" aria-label="Search help" placeholder="search help">' + HELP.map(x => '<button data-id="' + x.id + '">' + x.t + "</button>").join("");
    N.querySelectorAll("button").forEach(d => d.onclick = () => { showHelp(d.dataset.id); $("helpBody").focus(); });
    $("hq").oninput = () => searchHelp($("hq").value);
  }
  N.querySelectorAll("button").forEach(d => { d.classList.toggle("on", d.dataset.id === id); d.setAttribute("aria-current", d.dataset.id === id ? "page" : "false"); });
  const B = $("helpBody"); B.innerHTML = HELP.find(x => x.id === id).h; B.scrollTop = 0;
  B.querySelectorAll("a[data-h]").forEach(a => a.onclick = e => { e.preventDefault(); showHelp(a.dataset.h, a.dataset.k); });
  if (key) { const r = document.getElementById("h-" + key); if (r) { r.classList.add("hit"); r.scrollIntoView({block: "center"}); } }
}
function searchHelp(q) {
  q = q.trim().toLowerCase(); if (!q) return showHelp(helpCur);
  const B = $("helpBody"); let h = "<h2>Search: " + esc(q) + "</h2>";
  const tmp = document.createElement("div");
  for (const x of HELP) { tmp.innerHTML = x.h; const txt = tmp.textContent; let i = txt.toLowerCase().indexOf(q);
    if (i >= 0) h += '<p><a href="#" data-h="' + x.id + '"><b>' + x.t + "</b></a><br>\u2026" + esc(txt.slice(Math.max(0, i - 60), i + 120)) + "\u2026</p>"; }
  B.innerHTML = h;
  B.querySelectorAll("a[data-h]").forEach(a => a.onclick = e => { e.preventDefault(); showHelp(a.dataset.h); });
}

/* ------------------------------------------------------------ start */
(async function start() {
  try { INFO = await api("/api/info"); } catch (e) { document.body.innerHTML = '<p style="padding:2em">Open the address that <b>cstar --gui</b> printed.</p>'; return; }
  try { WATCH = JSON.parse(localStorage.getItem("cstar.watch") || "[]").map(e => ({expr: e, text: ""})); } catch (e) {}
  const f = INFO.file || localStorage.getItem("cstar.file") || "";
  if (f) await openPath(f); else setFile("", "/* A first C* program: open one with Open, or write it here and press Run (F5). */\n#include <stdlib.h>\n\nint a[100];\n\nmain()\n{\n    int i, sum;\n    forall i = 0 to 99 do\n        a[i] = i + 1;\n    sum = 0;\n    for (i = 0; i < 100; i++)\n        sum = sum + a[i];\n    cout << \"sum = \" << sum << endl;\n}\n");
  lastLines = lineCount();
  renderDebug();
  poll();
})();
</script>
</body>
</html>
)CSTARPAGE",
};
