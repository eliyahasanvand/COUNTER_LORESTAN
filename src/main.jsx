import React,{Suspense,useEffect,useRef,useState} from 'react';
import {createRoot} from 'react-dom/client';
import {Canvas,useFrame,useThree} from '@react-three/fiber';
import * as THREE from 'three';
import './style.css';

const maps=[
 ['خرم‌آباد','خیابان‌های مرکزی','khorramabad'],['قلعه فلک‌الافلاک','حوزه تاریخی','falak'],['زاگرس','دره‌های سنگی','zagros'],['آبشار بیشه','پناهگاه جنگلی','bishe'],['روستاهای لرستان','کوچه‌های سنگی','village'],['منطقه صنعتی','پاسگاه کارخانه','industry']
];

function Rock({p=[0,0,0],s=[1,1,1],c='#65594c'}){return <mesh position={p} scale={s} castShadow receiveShadow><dodecahedronGeometry args={[1,1]}/><meshStandardMaterial color={c} roughness={.92}/></mesh>}
function Building({p=[0,0,0],s=[4,3,4],c='#a78c70'}){return <group position={p}><mesh position={[0,s[1]/2,0]} castShadow receiveShadow><boxGeometry args={s}/><meshStandardMaterial color={c} roughness={.8}/></mesh>{[-1,1].map(x=><mesh key={x} position={[x*s[0]/4,s[1]*.58, s[2]/2+.01]}><planeGeometry args={[.7,.9]}/><meshStandardMaterial color="#172430" emissive="#d89a4a" emissiveIntensity={.12}/></mesh>)}</group>}

function Scene({mode,mapName}){
 const {camera}=useThree(); const keys=useRef({}); const [targets,setTargets]=useState([]);
 useEffect(()=>{camera.position.set(0,1.65,8); const dn=e=>keys.current[e.code]=true,up=e=>keys.current[e.code]=false; window.addEventListener('keydown',dn);window.addEventListener('keydown',shot);window.addEventListener('keyup',up); 
 function shot(e){if(e.code==='KeyR') document.dispatchEvent(new CustomEvent('reload'))}
 return()=>{window.removeEventListener('keydown',dn);window.removeEventListener('keydown',shot);window.removeEventListener('keyup',up)}},[camera]);
 useEffect(()=>{setTargets(Array.from({length:mode==='FFA'?7:5},(_,i)=>({id:i,x:((i*5.1)%18)-9,z:-5-((i*3)%12)})))},[mode]);
 useFrame((_,dt)=>{const k=keys.current,spd=(k.ShiftLeft?6:3.2)*dt; if(k.KeyW)camera.translateZ(-spd);if(k.KeyS)camera.translateZ(spd);if(k.KeyA)camera.translateX(-spd);if(k.KeyD)camera.translateX(spd);camera.position.x=THREE.MathUtils.clamp(camera.position.x,-17,17);camera.position.z=THREE.MathUtils.clamp(camera.position.z,-24,14)});
 return <>
  <color attach="background" args={['#9aa49a']}/><fog attach="fog" args={['#9aa49a',18,55]}/>
  <hemisphereLight intensity={1.4} color="#d9ebff" groundColor="#5b4937"/><directionalLight position={[12,20,8]} intensity={2.2} castShadow shadow-mapSize={[2048,2048]} shadow-camera-left={-30} shadow-camera-right={30} shadow-camera-top={30} shadow-camera-bottom={-30}/>
  <mesh rotation={[-Math.PI/2,0,0]} receiveShadow><planeGeometry args={[80,80,40,40]}/><meshStandardMaterial color={mapName.includes('زاگرس')?'#75654d':'#6f7658'} roughness={1}/></mesh>
  {Array.from({length:24},(_,i)=><Rock key={'r'+i} p={[((i*7)%32)-16,-.1,-8-(i*2)%25]} s={[1.5+(i%4)*.7,1+(i%3),1.4+(i%5)*.3]} c={i%3?'#756955':'#927a5d'}/>)}
  {[-12,-7,-2,3,8,13].map((x,i)=><Building key={i} p={[x,0,-8-(i%3)*5]} s={[4.2,3+(i%3),4]}/>)}
  {[-14,-9,10,15].map((x,i)=><Building key={'b'+i} p={[x,0,3+(i%2)*4]} s={[3.5,5,3.5]} c="#8f806b"/>)}
  <mesh position={[0,.08,-20]} rotation={[-Math.PI/2,0,0]}><boxGeometry args={[34,.08,4]}/><meshStandardMaterial color="#4a4540"/></mesh>
  {targets.map(t=><Enemy key={t.id} p={[t.x,0,t.z]}/>)}
 </>
}
function Enemy({p}){const ref=useRef();useFrame(({clock})=>{if(ref.current) ref.current.position.y=.05+Math.abs(Math.sin(clock.elapsedTime*2+p[0]))*.08});return <group ref={ref} position={p}><mesh position={[0,1,0]} castShadow><capsuleGeometry args={[.35,1.1,6,8]}/><meshStandardMaterial color="#252e25"/></mesh><mesh position={[0,1.9,0]} castShadow><sphereGeometry args={[.34,12,12]}/><meshStandardMaterial color="#9b755a"/></mesh><mesh position={[.5,1.05,.12]} rotation={[0,0,Math.PI/2]}><boxGeometry args={[.12,.12,1.2]}/><meshStandardMaterial color="#171a18"/></mesh></group>}

function Weapon(){return <group position={[.48,-.48,-1]} rotation={[-.1,0,0]}><mesh position={[0,0,0]} rotation={[Math.PI/2,0,0]}><boxGeometry args={[.18,.14,.8]}/><meshStandardMaterial color="#202421" metalness={.7} roughness={.3}/></mesh><mesh position={[0,-.25,.25]} rotation={[.25,0,0]}><boxGeometry args={[.16,.42,.18]}/><meshStandardMaterial color="#151715"/></mesh></group>}

function Game({onExit,mapName,mode}){const [ammo,setAmmo]=useState(30),[hp,setHp]=useState(100),[armor,setArmor]=useState(65),[time,setTime]=useState(180),[kills,setKills]=useState(0);
 useEffect(()=>{const i=setInterval(()=>setTime(t=>t>0?t-1:0),1000);const r=()=>setAmmo(30);document.addEventListener('reload',r);const s=e=>{if(e.code==='Mouse0'||e.which===1){} };window.addEventListener('mousedown',shoot);function shoot(){setAmmo(a=>a>0?a-1:0)};const esc=e=>{if(e.code==='Escape')onExit()};window.addEventListener('keydown',esc);return()=>{clearInterval(i);document.removeEventListener('reload',r);window.removeEventListener('mousedown',shoot);window.removeEventListener('keydown',esc)}},[]);
 const timeStr=`${Math.floor(time/60)}:${String(time%60).padStart(2,'0')}`;
 return <div className="game"><Canvas shadows camera={{fov:70}} gl={{antialias:true,powerPreference:'high-performance'}} onCreated={({gl})=>gl.setClearColor('#9aa49a')}><Suspense fallback={null}><Scene mode={mode} mapName={mapName}/><Weapon/></Suspense></Canvas>
  <div className="crosshair"><i/><i/><i/><i/></div><div className="topbar"><div><b>CT</b> ٥ <span>۰۷</span></div><strong>{timeStr}</strong><div><span>٥</span> <b className="ter">TR</b></div></div>
  <div className="objective">{mode==='Bomb'?'محل بمب: A':'حذف تیمی دشمن • {kills}/20'}</div>
  <div className="killfeed">JAVARYX <b>AK-47</b> دشمن №١</div>
  <div className="hud"><div className="bars"><span>+</span><strong>{hp}</strong><div><em style={{width:armor+'%'}}/></div></div><div className="ammo"><b>{ammo}</b><small>/ 90</small></div></div>
  <div className="minimap"><div className="mapgrid"/><div className="arrow"/><span>A</span><span>B</span></div>
 </div>
}

function App(){const [screen,setScreen]=useState('main'),[selected,setSelected]=useState(0),[mode,setMode]=useState('TDM');
 if(screen==='game')return <Game onExit={()=>setScreen('main')} mapName={maps[selected][0]} mode={mode}/>
 return <main className={`shell ${screen}`}><div className="mountains"/><header><div className="brand"><div className="crest">CL</div><div><h1>COUNTER <b>LORESTAN</b></h1><span>کانتر لرستان</span></div></div><div className="studio">JAVARYX STUDIOS</div></header>
 {screen==='main'&&<><nav><button className="active" onClick={()=>setScreen('maps')}>PLAY</button><button onClick={()=>setScreen('multi')}>MULTIPLAYER</button><button onClick={()=>setScreen('game')}>OFFLINE</button><button onClick={()=>setScreen('maps')}>MAP SELECT</button><button onClick={()=>setScreen('settings')}>SETTINGS</button><button onClick={()=>setScreen('loadout')}>WEAPON LOADOUT</button><button onClick={()=>setScreen('profile')}>PROFILE</button></nav><footer><span>REGION: <b>IRAN • 28ms</b></span><span>V 1.0.0</span></footer></>}
 {screen==='maps'&&<section className="panel maps"><div className="panelhead"><button onClick={()=>setScreen('main')}>←</button><div><small>SELECT THEATER</small><h2>MAP SELECTION</h2></div></div><div className="mapgridcards">{maps.map((m,i)=><button className={selected===i?'selected':''} onClick={()=>setSelected(i)} key={m[0]}><div className="mapthumb"><div className="sun"/><div className="hills"/><div className="fort"/></div><strong>{m[0]}</strong><small>{m[1]}</small></button>)}</div><div className="modes">{[['Team Deathmatch','TDM'],['Bomb Defusal','Bomb'],['Free For All','FFA'],['Practice','Practice']].map(x=><button key={x[1]} className={mode===x[1]?'on':''} onClick={()=>setMode(x[1])}>{x[0]}</button>)}</div><button className="deploy" onClick={()=>setScreen('game')}>DEPLOY <span>»</span></button></section>}
 {(screen==='multi'||screen==='settings'||screen==='loadout'||screen==='profile')&&<section className="panel simple"><div className="panelhead"><button onClick={()=>setScreen('main')}>←</button><h2>{{multi:'MULTIPLAYER',settings:'SETTINGS',loadout:'WEAPON LOADOUT',profile:'PROFILE'}[screen]}</h2></div><p>{screen==='multi'?'Regional servers ready • ٠ players':'این بخش در نسخه نمایشی فعال است.'}</p>{screen==='loadout'&&<div className="guns"><b>AK-47</b><b>M4A1</b><b>GLOCK-18</b></div>}<button className="deploy" onClick={()=>setScreen(screen==='multi'?'maps':'main')}>CONTINUE</button></section>}
 </main>
}
createRoot(document.getElementById('root')).render(<App/>);
