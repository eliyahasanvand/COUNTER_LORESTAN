import React,{Suspense,useEffect,useMemo,useRef,useState} from 'react';
import {createRoot} from 'react-dom/client';
import {Canvas,useFrame,useThree} from '@react-three/fiber';
import * as THREE from 'three';
import './style.css';

const maps=[
 ['خرم‌آباد','خیابان‌های مرکزی','khorramabad'],['قلعه فلک‌الافلاک','حوزه تاریخی','falak'],['زاگرس','دره‌های سنگی','zagros'],['آبشار بیشه','پناهگاه جنگلی','bishe'],['روستاهای لرستان','کوچه‌های سنگی','village'],['منطقه صنعتی','پاسگاه کارخانه','industry']
];

const textureCache=new Map();
function makeTexture(base,mark,kind='stone'){
 const key=[base,mark,kind].join('|');if(textureCache.has(key))return textureCache.get(key);
 const canvas=document.createElement('canvas');canvas.width=canvas.height=256;const ctx=canvas.getContext('2d');
 ctx.fillStyle=base;ctx.fillRect(0,0,256,256);let seed=kind.length*311;
 const rnd=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296};
 if(kind==='fabric'){for(let y=0;y<256;y+=10){ctx.fillStyle=y%20===0?mark:base;ctx.fillRect(0,y,256,2);for(let x=0;x<256;x+=16){ctx.fillStyle=rnd()>.5?mark:base;ctx.fillRect(x,y,2,10)}}}
 else{for(let i=0;i<300;i++){ctx.globalAlpha=.08+rnd()*.25;ctx.fillStyle=rnd()>.5?mark:'#171714';const x=rnd()*256,y=rnd()*256;
  if(kind==='stone'){ctx.beginPath();ctx.ellipse(x,y,4+rnd()*18,3+rnd()*8,rnd(),0,Math.PI*2);ctx.fill()}
  else ctx.fillRect(x,y,1+rnd()*4,1+rnd()*4)}ctx.globalAlpha=1;
  if(kind==='stone'){ctx.strokeStyle='rgba(25,22,18,.35)';for(let y=22;y<256;y+=48){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(256,y);ctx.stroke();for(let x=(y%3)*20;x<256;x+=64){ctx.beginPath();ctx.moveTo(x,y-48);ctx.lineTo(x,y);ctx.stroke()}}}}
 const tex=new THREE.CanvasTexture(canvas);tex.colorSpace=THREE.SRGBColorSpace;tex.wrapS=tex.wrapT=THREE.RepeatWrapping;tex.anisotropy=4;textureCache.set(key,tex);return tex
}

function Terrain({mountain,segments}){
 const geometry=useMemo(()=>{const n=segments,size=80,positions=[],uv=[],indices=[];
  for(let z=0;z<=n;z++)for(let x=0;x<=n;x++){const wx=(x/n-.5)*size,wz=(z/n-.5)*size;
   const hills=mountain?(Math.sin(wx*.22)*Math.cos(wz*.16)*1.5+Math.sin(wx*.48+wz*.31)*.42):Math.sin(wx*.15)*Math.cos(wz*.18)*.12;
   positions.push(wx,hills-.18,wz);uv.push(x/n*12,z/n*12)}
  for(let z=0;z<n;z++)for(let x=0;x<n;x++){const a=z*(n+1)+x,b=a+1,c=a+n+1,d=c+1;indices.push(a,c,b,b,c,d)}
  const g=new THREE.BufferGeometry();g.setAttribute('position',new THREE.Float32BufferAttribute(positions,3));g.setAttribute('uv',new THREE.Float32BufferAttribute(uv,2));g.setIndex(indices);g.computeVertexNormals();return g},[mountain,segments]);
 const tex=useMemo(()=>makeTexture(mountain?'#675d49':'#77745e','#a59775','dirt'),[mountain]);
 return <mesh geometry={geometry} receiveShadow><meshStandardMaterial map={tex} color="#b9ae91" roughness={1}/></mesh>
}

function InstancedRocks({count,detail,colors}){
 const refs=[useRef(),useRef()];
 const geo=useMemo(()=>new THREE.DodecahedronGeometry(1,detail),[detail]);
 useEffect(()=>{const dummy=new THREE.Object3D();
  colors.forEach((c,ci)=>{const mesh=refs[ci].current;if(!mesh)return;
   for(let i=ci;i<count;i+=colors.length){dummy.position.set(((i*7)%32)-16,-.1,-8-(i*2)%25);
    dummy.scale.set(1.5+(i%4)*.7,1+(i%3),1.4+(i%5)*.3);dummy.rotation.set((i%3)*.2,(i*1.3)%6,0);dummy.updateMatrix();mesh.setMatrixAt(Math.floor(i/colors.length),dummy.matrix)}
   mesh.instanceMatrix.needsUpdate=true})},[count,colors]);
 const materials=useMemo(()=>colors.map(c=>new THREE.MeshStandardMaterial({map:makeTexture(c,'#b5a68b','stone'),color:c,roughness:.86})),[colors]);
 return colors.map((c,ci)=><instancedMesh key={c} ref={refs[ci]} args={[geo,materials[ci],Math.ceil(count/colors.length)]} castShadow receiveShadow/>)
}

function Building({p=[0,0,0],s=[4,3,4],c='#a78c70'}){
 const tex=useMemo(()=>makeTexture(c,'#463c31','stone'),[c]);
 return <group position={p}><mesh position={[0,s[1]/2,0]} castShadow receiveShadow><boxGeometry args={[...s,3,3,3]}/><meshStandardMaterial map={tex} color={c} roughness={.88}/></mesh>
 {[-1,1].map(x=><group key={x} position={[x*s[0]/4,s[1]*.58,s[2]/2+.02]}><mesh><boxGeometry args={[.9,1.08,.12]}/><meshStandardMaterial color="#554a3c"/></mesh><mesh position={[0,0,.07]}><planeGeometry args={[.64,.8]}/><meshStandardMaterial color="#172430" emissive="#d89a4a" emissiveIntensity={.12}/></mesh></group>)}</group>
}

function Enemy({p,seed}){const ref=useRef();const cloth=useMemo(()=>makeTexture('#343b32','#b6975b','fabric'),[]);
 useFrame(({clock})=>{if(ref.current)ref.current.position.y=.04+Math.abs(Math.sin(clock.elapsedTime*2+seed))*.06});
 return <group ref={ref} position={p}>
  <mesh position={[0,1.03,0]} castShadow><capsuleGeometry args={[.34,.98,8,16]}/><meshStandardMaterial map={cloth} color="#78806d" roughness={.95}/></mesh>
  <mesh position={[0,.88,0]} castShadow><cylinderGeometry args={[.37,.35,.15,20]}/><meshStandardMaterial map={cloth} color="#aa8653"/></mesh>
  <mesh position={[0,1.82,0]} castShadow><sphereGeometry args={[.29,20,16]}/><meshStandardMaterial color="#a8795d" roughness={.84}/></mesh>
  <mesh position={[0,2.1,0]} castShadow><cylinderGeometry args={[.31,.27,.15,20]}/><meshStandardMaterial map={cloth} color="#303a31"/></mesh>
  <mesh position={[0,2.2,0]} castShadow><sphereGeometry args={[.29,16,12,0,Math.PI*2,0,Math.PI*.48]}/><meshStandardMaterial color="#384237"/></mesh>
  <mesh position={[0,1.37,.32]}><boxGeometry args={[.3,.16,.03]}/><meshStandardMaterial map={cloth} color="#c3a361"/></mesh>
  <mesh position={[.08,1.48,.29]} rotation={[0,0,-.42]}><boxGeometry args={[.12,.92,.035]}/><meshStandardMaterial map={cloth} color="#9f704d"/></mesh>
  {[-1,1].map(side=><mesh key={side} position={[side*.48,1.08,.12]} rotation={[0,0,side*.12]} castShadow><capsuleGeometry args={[.11,.62,6,12]}/><meshStandardMaterial map={cloth} color="#465044"/></mesh>)}
  <mesh position={[.5,1.12,.18]} rotation={[0,0,Math.PI/2]} castShadow><boxGeometry args={[.13,.14,1.15]}/><meshStandardMaterial color="#191c19" metalness={.72} roughness={.3}/></mesh>
 </group>
}

function Scene({mode,mapName,quality,input}){
 const {camera}=useThree();const keys=useRef({});const [targets,setTargets]=useState([]);
 const cfg=quality==='Low'?{seg:48,rocks:20,detail:1,shadow:512}:quality==='Medium'?{seg:80,rocks:36,detail:2,shadow:1024}:{seg:112,rocks:56,detail:3,shadow:1024};
 useEffect(()=>{camera.position.set(0,1.65,8);camera.rotation.order='YXZ';
  const dn=e=>keys.current[e.code]=true,up=e=>keys.current[e.code]=false;
  const look=e=>{if(document.pointerLockElement){camera.rotation.y-=e.movementX*.002;camera.rotation.x=THREE.MathUtils.clamp(camera.rotation.x-e.movementY*.002,-1.25,1.25)}};
  window.addEventListener('keydown',dn);window.addEventListener('keyup',up);window.addEventListener('mousemove',look);
  return()=>{window.removeEventListener('keydown',dn);window.removeEventListener('keyup',up);window.removeEventListener('mousemove',look)}},[camera]);
 useEffect(()=>{setTargets(Array.from({length:mode==='FFA'?7:5},(_,i)=>({id:i,x:((i*5.1)%18)-9,z:-5-((i*3)%12)})))},[mode]);
 useFrame((_,dt)=>{const k=keys.current,I=input.current;
  camera.rotation.y-=I.lookX*.004;camera.rotation.x=THREE.MathUtils.clamp(camera.rotation.x-I.lookY*.004,-1.25,1.25);I.lookX=I.lookY=0;
  const spd=(k.ShiftLeft?6:3.4)*Math.min(dt,.05);
  const f=(k.KeyW?1:0)-(k.KeyS?1:0)+I.moveY, r=(k.KeyD?1:0)-(k.KeyA?1:0)+I.moveX;
  camera.translateZ(-f*spd);camera.translateX(r*spd);
  camera.position.y=THREE.MathUtils.damp(camera.position.y,(k.ControlLeft||I.crouch)?1.05:1.65,10,dt);
  camera.position.x=THREE.MathUtils.clamp(camera.position.x,-17,17);camera.position.z=THREE.MathUtils.clamp(camera.position.z,-24,14)});
 const rockColors=useMemo(()=>['#756955','#927a5d'],[]);
 return <>
  <color attach="background" args={['#9aa49a']}/><fog attach="fog" args={['#9aa49a',18,55]}/>
  <hemisphereLight intensity={1.4} color="#d9ebff" groundColor="#5b4937"/>
  <directionalLight position={[12,20,8]} intensity={2.2} castShadow shadow-mapSize={[cfg.shadow,cfg.shadow]} shadow-camera-left={-30} shadow-camera-right={30} shadow-camera-top={30} shadow-camera-bottom={-30}/>
  <Terrain mountain={mapName.includes('زاگرس')||mapName.includes('بیشه')} segments={cfg.seg}/>
  <InstancedRocks count={cfg.rocks} detail={cfg.detail} colors={rockColors}/>
  {[-12,-7,-2,3,8,13].map((x,i)=><Building key={i} p={[x,0,-8-(i%3)*5]} s={[4.2,3+(i%3),4]}/>)}
  {[-14,-9,10,15].map((x,i)=><Building key={'b'+i} p={[x,0,3+(i%2)*4]} s={[3.5,5,3.5]} c="#8f806b"/>)}
  <mesh position={[0,.08,-20]} rotation={[-Math.PI/2,0,0]}><boxGeometry args={[34,.08,4]}/><meshStandardMaterial color="#4a4540"/></mesh>
  {targets.map(t=><Enemy key={t.id} p={[t.x,0,t.z]} seed={t.x}/>)}
 </>
}

function Weapon({input}){const ref=useRef();useFrame(({clock})=>{if(!ref.current)return;
 const kick=input.current.recoil||0;ref.current.position.z=-1+kick*.12;ref.current.rotation.x=-.1+kick*.18});
 return <group ref={ref} position={[.48,-.48,-1]} rotation={[-.1,0,0]}>
  <mesh position={[0,0,0]} rotation={[Math.PI/2,0,0]}><boxGeometry args={[.18,.14,.8]}/><meshStandardMaterial color="#202421" metalness={.7} roughness={.3}/></mesh>
  <mesh position={[0,-.25,.25]} rotation={[.25,0,0]}><boxGeometry args={[.16,.42,.18]}/><meshStandardMaterial color="#151715"/></mesh>
 </group>
}

function TouchControls({input,onReload,onFire}){
 const stick=useRef(null),look=useRef(null);
 const bindStick=e=>{stick.current={id:e.pointerId,x:e.clientX,y:e.clientY};e.currentTarget.setPointerCapture(e.pointerId)};
 const moveStick=e=>{if(!stick.current||stick.current.id!==e.pointerId)return;
  const dx=e.clientX-stick.current.x,dy=e.clientY-stick.current.y;
  input.current.moveX=THREE.MathUtils.clamp(dx/60,-1,1);input.current.moveY=THREE.MathUtils.clamp(-dy/60,-1,1)};
 const endStick=e=>{if(stick.current&&stick.current.id===e.pointerId){stick.current=null;input.current.moveX=input.current.moveY=0}};
 const bindLook=e=>{look.current={id:e.pointerId,x:e.clientX,y:e.clientY};e.currentTarget.setPointerCapture(e.pointerId)};
 const moveLook=e=>{if(!look.current||look.current.id!==e.pointerId)return;
  input.current.lookX=e.clientX-look.current.x;input.current.lookY=e.clientY-look.current.y;
  look.current.x=e.clientX;look.current.y=e.clientY};
 const endLook=e=>{if(look.current&&look.current.id===e.pointerId)look.current=null};
 const press=(k,v)=>e=>{e.preventDefault();e.stopPropagation();input.current[k]=v};
 return <div className="touch-layer">
  <div className="stick" onPointerDown={bindStick} onPointerMove={moveStick} onPointerUp={endStick} onPointerCancel={endStick}><span/></div>
  <div className="lookpad" onPointerDown={bindLook} onPointerMove={moveLook} onPointerUp={endLook} onPointerCancel={endLook}/>
  <div className="touch-buttons">
   <button className="tbtn fire" onPointerDown={e=>{press('fire',true)(e);onFire()}} onPointerUp={press('fire',false)} onPointerCancel={press('fire',false)}>FIRE</button>
   <button className="tbtn" onPointerDown={press('ads',true)} onPointerUp={press('ads',false)}>ADS</button>
   <button className="tbtn" onPointerDown={e=>{e.stopPropagation();onReload()}}>RELOAD</button>
   <button className="tbtn" onPointerDown={press('crouch',true)} onPointerUp={press('crouch',false)}>CROUCH</button>
  </div>
 </div>
}

function Game({onExit,mapName,mode,quality,setQuality}){
 const [ammo,setAmmo]=useState(30),[hp,setHp]=useState(100),[armor]=useState(65),[time,setTime]=useState(180),[kills,setKills]=useState(0);
 const input=useRef({moveX:0,moveY:0,lookX:0,lookY:0,fire:false,ads:false,crouch:false,recoil:0});
 const mouseDown=useRef(false);
 useEffect(()=>{const i=setInterval(()=>setTime(t=>t>0?t-1:0),1000);
  const reload=()=>setAmmo(30);document.addEventListener('reload',reload);
  const down=()=>{mouseDown.current=true;setAmmo(a=>a>0?a-1:0);input.current.recoil=1};
  const up=()=>mouseDown.current=false;
  const esc=e=>{if(e.code==='Escape')onExit()};
  const auto=setInterval(()=>{if((mouseDown.current||input.current.fire)&&ammo>0){setAmmo(a=>a>0?a-1:0);input.current.recoil=1}},120);
  const decay=setInterval(()=>input.current.recoil*=.7,40);
  window.addEventListener('mousedown',down);window.addEventListener('mouseup',up);window.addEventListener('keydown',esc);
  return()=>{clearInterval(i);clearInterval(auto);clearInterval(decay);document.removeEventListener('reload',reload);window.removeEventListener('mousedown',down);window.removeEventListener('mouseup',up);window.removeEventListener('keydown',esc)}},[ammo,onExit]);
 const timeStr=`${Math.floor(time/60)}:${String(time%60).padStart(2,'0')}`;
 const dpr=quality==='Low'?.75:quality==='Medium'?1:1.5;
 return <div className="game"><Canvas shadows dpr={dpr} performance={{min:.5}} camera={{fov:70}} gl={{antialias:quality!=='Low',powerPreference:'high-performance'}}
  onCreated={({gl})=>gl.setClearColor('#9aa49a')} onPointerDown={e=>{if(!e.target.classList.contains('touch-layer'))e.target.requestPointerLock?.()}}>
  <Suspense fallback={null}><Scene mode={mode} mapName={mapName} quality={quality} input={input}/><Weapon input={input}/></Suspense></Canvas>
  <TouchControls input={input} onReload={()=>document.dispatchEvent(new CustomEvent('reload'))} onFire={()=>{setAmmo(a=>a>0?a-1:0);input.current.recoil=1}}/>
  <div className="crosshair"><i/><i/><i/><i/></div><div className="topbar"><div><b>CT</b> ٥ <span>۰۷</span></div><strong>{timeStr}</strong><div><span>٥</span> <b className="ter">TR</b></div></div>
  <div className="objective">{mode==='Bomb'?'محل بمب: A':`حذف تیمی دشمن • ${kills}/20`}</div>
  <div className="killfeed">JAVARYX <b>AK-47</b> دشمن №١</div>
  <div className="hud"><div className="bars"><span>+</span><strong>{hp}</strong><div><em style={{width:armor+'%'}}/></div></div><div className="ammo"><b>{ammo}</b><small>/ 90</small></div></div>
  <div className="minimap"><div className="mapgrid"/><div className="arrow"/><span>A</span><span>B</span></div>
  <div className="quality-picker">{['Low','Medium','High'].map(q=><button key={q} className={quality===q?'on':''} onClick={()=>setQuality(q)}>{q}</button>)}<button onClick={onExit}>EXIT</button></div>
 </div>
}

function App(){const [screen,setScreen]=useState('main'),[selected,setSelected]=useState(0),[mode,setMode]=useState('TDM'),[quality,setQuality]=useState('Medium');
 if(screen==='game')return <Game onExit={()=>setScreen('main')} mapName={maps[selected][0]} mode={mode} quality={quality} setQuality={setQuality}/>
 return <main className={`shell ${screen}`}><div className="mountains"/><header><div className="brand"><div className="crest">CL</div><div><h1>COUNTER <b>LORESTAN</b></h1><span>کانتر لرستان</span></div></div><div className="studio">JAVARYX STUDIOS</div></header>
 {screen==='main'&&<><nav><button className="active" onClick={()=>setScreen('maps')}>PLAY</button><button onClick={()=>setScreen('multi')}>MULTIPLAYER</button><button onClick={()=>setScreen('game')}>OFFLINE</button><button onClick={()=>setScreen('maps')}>MAP SELECT</button><button onClick={()=>setScreen('settings')}>SETTINGS</button><button onClick={()=>setScreen('loadout')}>WEAPON LOADOUT</button><button onClick={()=>setScreen('profile')}>PROFILE</button></nav><footer><span>REGION: <b>IRAN • 28ms</b></span><span>V 1.0.0</span></footer></>}
 {screen==='maps'&&<section className="panel maps"><div className="panelhead"><button onClick={()=>setScreen('main')}>←</button><div><small>SELECT THEATER</small><h2>MAP SELECTION</h2></div></div><div className="mapgridcards">{maps.map((m,i)=><button className={selected===i?'selected':''} onClick={()=>setSelected(i)} key={m[0]}><div className="mapthumb"><div className="sun"/><div className="hills"/><div className="fort"/></div><strong>{m[0]}</strong><small>{m[1]}</small></button>)}</div><div className="modes">{[['Team Deathmatch','TDM'],['Bomb Defusal','Bomb'],['Free For All','FFA'],['Practice','Practice']].map(x=><button key={x[1]} className={mode===x[1]?'on':''} onClick={()=>setMode(x[1])}>{x[0]}</button>)}</div><button className="deploy" onClick={()=>setScreen('game')}>DEPLOY <span>»</span></button></section>}
 {(screen==='multi'||screen==='settings'||screen==='loadout'||screen==='profile')&&<section className="panel simple"><div className="panelhead"><button onClick={()=>setScreen('main')}>←</button><h2>{{multi:'MULTIPLAYER',settings:'SETTINGS',loadout:'WEAPON LOADOUT',profile:'PROFILE'}[screen]}</h2></div>
 {screen==='settings'?<div className="modes">{['Low','Medium','High'].map(q=><button key={q} className={quality===q?'on':''} onClick={()=>setQuality(q)}>{q} QUALITY</button>)}</div>:<p>{screen==='multi'?'Regional servers ready • ٠ players':'این بخش در نسخه نمایشی فعال است.'}</p>}
 {screen==='loadout'&&<div className="guns"><b>AK-47</b><b>M762</b><b>GLOCK-18</b></div>}<button className="deploy" onClick={()=>setScreen(screen==='multi'?'maps':'main')}>CONTINUE</button></section>}
 </main>
}
createRoot(document.getElementById('root')).render(<App/>);
