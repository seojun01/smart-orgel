#!/usr/bin/env python3
"""Generate an interactive 3D viewer HTML from assembly.glb (base64-embedded)."""
import base64, json, pathlib
HERE = pathlib.Path(__file__).resolve().parent

glb = (HERE / "assembly.glb").read_bytes()
b64 = base64.b64encode(glb).decode()
report = json.loads((HERE / "report.json").read_text())
parts = [{"name": r["part"], "watertight": r["watertight"], "faces": r["faces"],
          "volume_cm3": r["volume_mm3"]/1000.0} for r in report]

html = """<!doctype html>
<html lang="ko"><head><meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1"/>
<title>Smart 오르골 · 오디세우스 조립도</title>
<style>
  body{margin:0;font-family:system-ui,-apple-system,sans-serif;background:var(--card,#14161a);color:var(--foreground,#e8e6e3)}
  #c{width:100%;height:58vh;min-height:360px;display:block}
  .bar{display:flex;flex-wrap:wrap;gap:8px;padding:10px 14px;border-bottom:1px solid var(--border,#2a2d33)}
  .bar label{font-size:12px;color:var(--muted-foreground,#9aa0aa);display:flex;gap:5px;align-items:center}
  .bar button{background:none;border:1px solid var(--border,#2a2d33);color:inherit;border-radius:6px;padding:4px 10px;font-size:12px;cursor:pointer}
  .bar button:hover{border-color:var(--accent,#7aa2ff)}
  table{border-collapse:collapse;font-size:13px;margin:0 14px 20px}
  th,td{text-align:left;padding:5px 16px 5px 0;border-bottom:1px solid var(--border,#2a2d33)}
  th{color:var(--muted-foreground,#9aa0aa);font-weight:500}
  .dim{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px;margin:0 14px 24px}
  .dim div{background:var(--card,#14161a);border:1px solid var(--border,#2a2d33);border-radius:8px;padding:8px 10px}
  .dim b{font-size:13px;display:block}.dim span{font-size:11px;color:var(--muted-foreground,#9aa0aa)}
</style></head><body>
<div class="bar">
  <label><input type="checkbox" id="auto"> 자동 회전</label>
  <button id="reset">시점 초기화</button>
  <button id="explode">분해 보기</button>
  <button id="wire">와이어프레임</button>
</div>
<canvas id="c"></canvas>
<table><thead><tr><th>부품</th><th>Watertight</th><th>삼각형</th><th>부피(cm³)</th></tr></thead>
<tbody id="tb"></tbody></table>
<div class="dim">
  <div><b>바디 110×110×46</b><span>PLA · 15% infill · 0.2mm</span></div>
  <div><b>회전판 Ø57</b><span>28BYJ-48 축 연동 (D컷 보어)</span></div>
  <div><b>오디세우스 58mm</b><span>피규어 STL 교체 가능</span></div>
  <div><b>Ø5.4 peg 홀</b><span>피규어 프레스 핏</span></div>
</div>
<script src="https://cdn.jsdelivr.net/npm/three@0.160.0/build/three.min.js"></script>
<script src="https://cdn.jsdelivr.net/npm/three@0.160.0/examples/js/loaders/GLTFLoader.js"></script>
<script>
const PARTS = __PARTS__;
const tb = document.getElementById('tb');
for (const p of PARTS){
  const tr = document.createElement('tr');
  tr.innerHTML = `<td>${p.name}</td><td>${p.watertight?'✅':'⚠️'}</td><td>${p.faces.toLocaleString()}</td><td>${p.volume_cm3.toFixed(1)}</td>`;
  tb.appendChild(tr);
}
// --- three.js scene ---
const canvas = document.getElementById('c');
const renderer = new THREE.WebGLRenderer({canvas, antialias:true});
renderer.setPixelRatio(devicePixelRatio);
const scene = new THREE.Scene();
scene.background = new THREE.Color(0x14161a);
const camera = new THREE.PerspectiveCamera(45, 1, 1, 5000);
const resetCam = ()=>{ camera.position.set(200,-260,190); camera.lookAt(0,0,20); };
resetCam();
scene.add(new THREE.AmbientLight(0xffffff, 0.55));
const d1 = new THREE.DirectionalLight(0xffffff, 1.1); d1.position.set(200,-150,300); scene.add(d1);
const d2 = new THREE.DirectionalLight(0x9db4ff, 0.5); d2.position.set(-200,200,100); scene.add(d2);

let model=null;
const loader = new THREE.GLTFLoader();
loader.parse(Uint8Array.from(atob("__B64__"), c=>c.charCodeAt(0)), '', gltf=>{
  model = gltf.scene;
  scene.add(model);
  const box = new THREE.Box3().setFromObject(model);
  const ctr = box.getCenter(new THREE.Vector3());
  camera.position.set(ctr.x+200, ctr.y-260, ctr.z+190);
  camera.lookAt(ctr);
}, e=>console.error(e));

// --- drag-to-orbit (no OrbitControls dependency) ---
let drag=null;
canvas.addEventListener('pointerdown',e=>{ drag={x:e.clientX,y:e.clientY,ax:camera.rotation.x,ay:camera.rotation.y}; });
window.addEventListener('pointermove',e=>{ if(!drag)return;
  camera.rotation.order='YXZ';
  camera.rotation.y = drag.ay + (e.clientX-drag.x)*0.008;
  camera.rotation.x = Math.max(-1.2,Math.min(1.2, drag.ax + (e.clientY-drag.y)*0.008));
});
window.addEventListener('pointerup',()=>drag=null);
canvas.addEventListener('wheel',e=>{ e.preventDefault();
  camera.position.multiplyScalar(e.deltaY>0?1.08:0.92);
});

document.getElementById('reset').onclick = ()=>{ resetCam(); };
const auto = document.getElementById('auto');
const wire = document.getElementById('wire');
wire.onclick = ()=>{ if(model) model.traverse(o=>{ if(o.material) o.material.wireframe = !o.material.wireframe; }); };
let exploded=false;
const explode = document.getElementById('explode');
explode.onclick = ()=>{ if(!model) return; exploded=!exploded;
  model.traverse(o=>{ if(o.isMesh){
    o.position.y = exploded ? o.userData.by + (o.userData.ex??0) : (o.userData.by??0);
  }});
};
if(model) model.traverse(o=>{ if(o.isMesh) o.userData.by = o.position.y; });

function resize(){ const w=canvas.clientWidth,h=canvas.clientHeight;
  renderer.setSize(w,h,false); camera.aspect=w/h; camera.updateProjectionMatrix(); }
window.addEventListener('resize',resize); resize();

let t0=performance.now();
function tick(now){
  const dt=(now-t0)/1000; t0=now;
  if(auto.checked && model) model.rotation.y += dt*0.5;
  renderer.render(scene,camera);
  requestAnimationFrame(tick);
}
requestAnimationFrame(tick);
</script></body></html>"""

html = html.replace("__PARTS__", json.dumps(parts))
html = html.replace("__B64__", b64)
out = HERE / "assembly_viewer.html"
pathlib.Path(out).write_text(html)
print(f"✅ wrote {out}  ({len(html)//1024} KB)")