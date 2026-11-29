import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(here, "../../../..");
const basePath = path.join(repoRoot, "runtime-agent/examples/workspace-multi-target-tot/lavic-scenario/multi-target-tot-lavic-scenario.json");
const outputPath = path.join(here, "contested-air-sead-lavic-scenario.json");
const manifestPath = path.join(here, "validation/expected-manifest.json");
const base = JSON.parse(fs.readFileSync(basePath, "utf8"))[0];
const clone = structuredClone;
const slug = (value) => value.replaceAll("-", "_");
const BLUE = "camp_227416402158235648";
const RED = "camp_227416399215669248";
const NPC = "NPC";
const SENSING_RANGE_SCALE = 1 / 3;

const prototypes = {
  support: base.agents.find((a) => a.entitySignature === "blue-airbase-01"),
  aircraft: base.agents.find((a) => a.entitySignature === "blue-strike-01"),
  uav: base.agents.find((a) => a.entitySignature === "blue-isr-uav-01"),
  missile: base.agents.find((a) => a.entitySignature === "blue-cm-01"),
  target: base.agents.find((a) => a.entitySignature === "red-radar-a1"),
};
if (Object.values(prototypes).some((value) => !value)) throw new Error("S02 reusable templates are incomplete");

const blueWeapons = [
  ...Array.from({ length: 4 }, (_, i) => ({ id: `blue-arm-0${i + 1}`, carrier: `blue-strike-0${i + 1}`, target: i === 0 ? "red-ewr-01" : i < 3 ? `red-sam-radar-0${i}` : "red-sam-launcher-01", type: "anti_radiation_missile" })),
  ...Array.from({ length: 4 }, (_, i) => ({ id: `blue-pgm-0${i + 1}`, carrier: `blue-strike-0${i + 1}`, target: i < 2 ? "red-c2-01" : `red-sam-launcher-0${i - 1}`, type: "precision_guided_munition" })),
  ...Array.from({ length: 4 }, (_, i) => ({ id: `blue-aam-0${i + 1}`, carrier: `blue-strike-0${i + 1}`, target: i % 2 === 0 ? "red-interceptor-01" : "red-interceptor-02", type: "air_to_air_missile" })),
];
const redWeapons = [
  { id: "red-aam-01", carrier: "red-interceptor-01", target: "blue-awacs-01", type: "air_to_air_missile" },
  { id: "red-aam-02", carrier: "red-interceptor-02", target: "blue-ew-01", type: "air_to_air_missile" },
  { id: "red-sam-01", carrier: "red-sam-launcher-01", target: "blue-strike-01", type: "surface_to_air_missile" },
  { id: "red-sam-02", carrier: "red-sam-launcher-01", target: "blue-strike-02", type: "surface_to_air_missile" },
  { id: "red-sam-03", carrier: "red-sam-launcher-02", target: "blue-strike-03", type: "surface_to_air_missile" },
  { id: "red-sam-04", carrier: "red-sam-launcher-02", target: "blue-strike-04", type: "surface_to_air_missile" },
];
const weapons = [...blueWeapons, ...redWeapons];

const northIngress = [[121.58,29.72,1000,160],[121.73,29.9,4500,220],[121.98,29.91,5500,240],[122.16,29.86,4200,230],[122.26,29.82,3500,220],[121.9,29.7,5000,240],[121.58,29.72,1000,180]];
const southIngress = [[121.58,29.7,1000,160],[121.74,29.62,4200,220],[121.98,29.66,5200,240],[122.16,29.74,4000,230],[122.26,29.82,3500,220],[121.88,29.62,5000,240],[121.58,29.7,1000,180]];
const capRoute = [[122.13,29.92,6500,230],[122.3,29.9,6500,230],[122.3,29.72,6500,230],[122.13,29.74,6500,230],[122.13,29.92,6500,230]];
const blueAirThreats = ["red-aam-01","red-aam-02","red-sam-01","red-sam-02"];

const platforms = [
  { id:"blue-airbase-01", name:"蓝方制空作战基地", kind:"support", camp:NPC, route:[[121.58,29.72,0,0]] },
  { id:"blue-awacs-01", name:"蓝方预警机", kind:"aircraft", role:"awacs", camp:BLUE, route:[[121.65,29.92,8500,180],[121.82,29.92,8500,180],[121.82,29.78,8500,180],[121.65,29.78,8500,180],[121.65,29.92,8500,180]], sensor:{usage:8,radius:80000}, threats:["red-aam-01","red-aam-02"] },
  { id:"blue-ew-01", name:"蓝方电子战机", kind:"aircraft", role:"electronic_warfare", camp:BLUE, route:[[121.76,29.87,7000,170],[121.93,29.87,7000,170],[121.93,29.76,7000,170],[121.76,29.76,7000,170],[121.76,29.87,7000,170]], sensor:{usage:2,radius:25000}, threats:["red-aam-01","red-aam-02"] },
  { id:"blue-ucav-01", name:"蓝方北路侦察无人机", kind:"uav", role:"isr_ucav", camp:BLUE, route:[[121.72,29.97,5000,120],[121.95,29.96,5000,120],[122.14,29.9,4500,110],[121.95,29.96,5000,120]], sensor:{usage:8,radius:12000}, threats:["red-sam-01","red-sam-02"] },
  { id:"blue-ucav-02", name:"蓝方南路侦察无人机", kind:"uav", role:"isr_ucav", camp:BLUE, route:[[121.72,29.65,5000,120],[121.96,29.67,5000,120],[122.16,29.74,4500,110],[121.96,29.67,5000,120]], sensor:{usage:8,radius:12000}, threats:["red-sam-03","red-sam-04"] },
  ...Array.from({length:4},(_,i)=>({id:`blue-strike-0${i+1}`,name:`蓝方攻击机 ${i+1}`,kind:"aircraft",role:"sead_strike",camp:BLUE,route:(i<2?northIngress:southIngress).map((p)=>[p[0],p[1]-(i%2)*0.01,p[2]+(i%2)*150,p[3]]),payloads:[`blue-arm-0${i+1}`,`blue-pgm-0${i+1}`,`blue-aam-0${i+1}`],sensor:{usage:8,radius:30000},threats:i<2?[`red-sam-0${i+1}`,`red-aam-0${i+1}`]:[`red-sam-0${i+1}`,`red-aam-0${i-1}`]})),
  { id:"red-interceptor-01", name:"红方截击机 1", kind:"aircraft", role:"interceptor", camp:RED, route:capRoute, payloads:["red-aam-01"], sensor:{usage:8,radius:30000}, threats:["blue-aam-01","blue-aam-03"] },
  { id:"red-interceptor-02", name:"红方截击机 2", kind:"aircraft", role:"interceptor", camp:RED, route:capRoute.map((p)=>[p[0]+0.015,p[1]-0.015,p[2]+200,p[3]]), payloads:["red-aam-02"], sensor:{usage:8,radius:30000}, threats:["blue-aam-02","blue-aam-04"] },
];

const ground = [
  {id:"red-c2-01",name:"红方区域防空指挥所",role:"command_post",location:[122.26,29.82,20],required:2,state:"destroyed",radius:120,accepted:["blue-pgm-01","blue-pgm-02"]},
  {id:"red-ewr-01",name:"红方远程警戒雷达",role:"early_warning_radar",location:[122.22,29.86,35],required:1,state:"disabled",radius:150,accepted:["blue-arm-01","blue-pgm-01"],sensor:{usage:8,radius:60000}},
  {id:"red-sam-radar-01",name:"红方防空雷达 1",role:"sam_radar",location:[122.18,29.9,25],required:1,state:"disabled",radius:150,accepted:["blue-arm-02"],sensor:{usage:8,radius:35000}},
  {id:"red-sam-radar-02",name:"红方防空雷达 2",role:"sam_radar",location:[122.19,29.73,25],required:1,state:"disabled",radius:150,accepted:["blue-arm-03"],sensor:{usage:8,radius:35000}},
  {id:"red-sam-launcher-01",name:"红方防空发射单元 1",role:"sam_launcher",location:[122.2,29.89,20],required:1,state:"destroyed",radius:150,accepted:["blue-arm-04","blue-pgm-03"],payloads:["red-sam-01","red-sam-02"]},
  {id:"red-sam-launcher-02",name:"红方防空发射单元 2",role:"sam_launcher",location:[122.21,29.72,20],required:1,state:"destroyed",radius:150,accepted:["blue-pgm-04"],payloads:["red-sam-03","red-sam-04"]},
];

function route(id, points){return {wpsKey:`wps_${slug(id)}`,wpsUsage:"mission_route",wpsKeyword:`${slug(id)}_route`,wpsFrame:0,wps:points.map(([lon,lat,alt,speed=0])=>({wpsCore:[lon,lat,alt,1,0],useExt:0,speed,roll:0,pitch:0,yaw:0,yawEx:0})),wpsGenPOIs:[],wpsPathPlanner:"",wpsGenFences:[],wpsGenTimeConsumed:0,wpsTalk:[`S01 route for ${id}`]};}
function getVar(agent,key){return agent.vardefs.find((v)=>v.varKeyword===key);}
function setVar(agent,key,value,type="String"){
  let def=getVar(agent,key); const values=(Array.isArray(value)?value:[value]).map(String);
  if(!def){def={varKeyword:key,varName:key,varSig:`Var_${slug(agent.entitySignature)}_${key}`,varNameI18n:key,i18nLabels:[],varType:type,stdCode:"",varSchema:{},varDefault:values,access:1,varDecorator:"",varDecoratorSettings:{},varIndexCode:0,varUnit:""};agent.vardefs.push(def);agent.varpool.push({varSig:def.varSig,varData:[...values]});}
  else {def.varType=type;def.varDefault=values;const pool=agent.varpool.find((v)=>v.varSig===def.varSig);if(pool)pool.varData=[...values];}
}
function rekey(agent,id){
  const mapping=new Map(); for(const def of agent.vardefs??[]){const old=def.varSig;def.varSig=`Var_${slug(id)}_${def.varKeyword}`;mapping.set(old,def.varSig);} for(const pool of agent.varpool??[]){pool.varSig=mapping.get(pool.varSig)??pool.varSig;}
  for(const item of agent.axns??[])item.scriptId=`action_s01_${slug(id)}_${slug(item.axnKeyword)}`;
  for(const item of agent.oodas??[])item.scriptId=`ooda_s01_${slug(id)}_${slug(item.oodaName)}`;
  if(agent.model){agent.model.sig=`asset_s01_${slug(id)}`;agent.model.modelName=`${agent.agentName} S01 模型`;agent.model=JSON.parse(JSON.stringify(agent.model).replaceAll("multi-target-tot-lavic-scenario/assets/","contested-air-sead-lavic-scenario/assets/"));}
}
function rekeyFields(agent,index){for(let f=0;f<(agent.fldmds??[]).length;f++){const field=agent.fldmds[f];const baseId=8100000+index*100+f*10;field.fldmdkey=String(baseId+1);field.fldmdkwd=`domain_${slug(agent.entitySignature)}_${f}`;for(let m=0;m<field.smds.length;m++){field.smds[m].fldid=String(baseId+1);field.smds[m].modsig=String(baseId+2+m);}}}
function common(agent,spec,index){agent.agentKey=`AGENTKEY_${slug(spec.id)}`;agent.entitySignature=spec.id;agent.agentName=spec.name;agent.agentNameI18n=spec.name;agent.agentKeyword=slug(spec.id);agent.agentDesc=`${spec.name}，S01 争夺制空与防空压制实例。`;agent.agentCamp=spec.camp;agent.agentCampName=spec.camp===BLUE?"蓝方":spec.camp===RED?"红方":"导调方";agent.waypoints=[route(spec.id,spec.route??[[...spec.location,0]])];agent.ncycles=1;agent.doctrines=[];agent.bts=[];agent.tsmarks=[];agent.subagents=[];rekey(agent,spec.id);rekeyFields(agent,index);setVar(agent,"runtime_agent_id",spec.id);setVar(agent,"side",spec.camp===BLUE?"blue":spec.camp===RED?"red":"neutral");setVar(agent,"platform_type",spec.role??spec.kind);setVar(agent,"startup_control",spec.kind==="uav"?"uav_autonomous":"runtime_agent");setVar(agent,"mission_phase",spec.kind==="uav"?"autonomous_start":"awaiting_runtime_command");setVar(agent,"resource_status","ready");if(spec.payloads)setVar(agent,"payload_ids",spec.payloads.join(","));return agent;}
function configureSensor(agent,spec){if(!spec.sensor||!agent.fldmds?.length)return;const field=agent.fldmds[0];field.fldmdName=spec.sensor.usage===2?"电子干扰":"雷达探测";field.fldmdNameI18n=field.fldmdName;field.passive=spec.sensor.usage===2?false:true;for(const smd of field.smds){smd.radius=spec.sensor.usage===8?spec.sensor.radius*SENSING_RANGE_SCALE:spec.sensor.radius;smd.frqusage=spec.sensor.usage;smd.wavesndrcv=spec.sensor.usage===2?1:2;}}
function addDamage(agent,spec,index){
  const target=prototypes.target;const echo=clone(target.fldmds.find((f)=>f.smds.some((s)=>s.frqusage===1)));agent.fldmds=[...(agent.fldmds??[]),echo];
  const echoOoda=clone(target.oodas.find((o)=>o.oodaName==="生成回波"));const hitOoda=clone(target.oodas.find((o)=>o.oodaName==="multiTargetHitAssessment"));agent.oodas=[...(agent.oodas??[]),echoOoda,hitOoda];rekeyFields(agent,index);
  const echoField=agent.fldmds.find((f)=>f.smds.some((s)=>s.frqusage===1));echoOoda.oodaScript=echoOoda.oodaScript.map((line)=>line.includes("var fldkey =")?`var fldkey = "${echoField.fldmdkwd}";`:line);
  setVar(agent,"target_status","intact");setVar(agent,"neutralized_status",spec.state??"destroyed");setVar(agent,"required_hits",spec.required??1,"Number");setVar(agent,"received_hits",0,"Number");setVar(agent,"hit_radius_m",spec.radius??120,"Number");
  const accepted=[...(spec.threats??spec.accepted??[]),"","",""] .slice(0,4);accepted.forEach((id,i)=>setVar(agent,`accepted_weapon_${i+1}_id`,id));setVar(agent,"hit_weapon_1_id","");setVar(agent,"hit_weapon_2_id","");setVar(agent,"last_hit_weapon_id","");setVar(agent,"objective_contribution",1,"Number");rekey(agent,spec.id);
}
function configureUavAutoFlight(agent){
  const routeKey=agent.waypoints?.[0]?.wpsKey;
  if(!routeKey)throw new Error(`UAV ${agent.entitySignature} has no mission route`);
  for(const keyword of ["AutoTakeOff","AutoFlyTo"]){
    const action=agent.axns?.find((item)=>item.axnKeyword===keyword);
    if(!action)throw new Error(`UAV ${agent.entitySignature} is missing ${keyword}`);
    action.axnScript=action.axnScript.map((line)=>line
      .replace("get();c","get();")
      .replace(/Agent\.waypointpacks\["[^"]+"\]/,`Agent.waypointpacks["${routeKey}"]`));
    action.axnScript=action.axnScript.filter((line)=>line.trim()!=="var position = Agent._position();");
  }
}
function aircraft(spec,index){const proto=spec.kind==="uav"?prototypes.uav:prototypes.aircraft;const agent=common(clone(proto),spec,index);if(spec.kind==="uav")configureUavAutoFlight(agent);configureSensor(agent,spec);addDamage(agent,spec,index);return agent;}
function fixed(spec,index){const agent=common(clone(prototypes.target),{...spec,camp:RED},index);agent.axns=(agent.axns??[]).filter((a)=>["LifeSpanInvalidStopStepClearRes","Recycle"].includes(a.axnKeyword));agent.oodas=[];addDamage(agent,spec,index);if(spec.sensor){const detect=clone(prototypes.uav.fldmds[0]);agent.fldmds.unshift(detect);configureSensor(agent,spec);rekeyFields(agent,index);const echoField=agent.fldmds.find((f)=>f.smds.some((s)=>s.frqusage===1));const echoOoda=agent.oodas.find((o)=>o.oodaName==="生成回波");echoOoda.oodaScript=echoOoda.oodaScript.map((line)=>line.includes("var fldkey =")?`var fldkey = "${echoField.fldmdkwd}";`:line);setVar(agent,"emitter_status","on");}
  if(spec.role.includes("radar")){const modsig=Number(agent.fldmds[0].smds[0].modsig);agent.axns.push({scriptId:`action_s01_${slug(spec.id)}_radarOff`,axnKeyword:"radarOff",axnName:"radarOff",axnNameI18n:"雷达静默",i18nLabels:[],axnIcon:"",vardefs:[],scriptLang:0,axnVersion:1,axnActivated:true,axnRunningPlan:0,axnAsync:false,axnRunningConds:["return true;"],axnScript:[`Agent.smd_set_status(${modsig},E_SMD_CTRL_OPTION_PAUSE);`,`Agent.variables[\"emitter_status\"].set(\"off\");`],axnViewDetails:[],scriptTalk:[],actionTypeOODA:"EmissionControl",axnDesc:"暂停雷达探测媒体。",access:1},{scriptId:`action_s01_${slug(spec.id)}_radarOn`,axnKeyword:"radarOn",axnName:"radarOn",axnNameI18n:"雷达开机",i18nLabels:[],axnIcon:"",vardefs:[],scriptLang:0,axnVersion:1,axnActivated:true,axnRunningPlan:0,axnAsync:false,axnRunningConds:["return true;"],axnScript:[`Agent.smd_set_status(${modsig},E_SMD_CTRL_OPTION_RESUME);`,`Agent.variables[\"emitter_status\"].set(\"on\");`],axnViewDetails:[],scriptTalk:[],actionTypeOODA:"EmissionControl",axnDesc:"恢复雷达探测媒体。",access:1});}
  rekey(agent,spec.id);return agent;}
function weapon(spec,index){const carrier=[...platforms,...ground].find((p)=>p.id===spec.carrier);const target=[...platforms,...ground].find((p)=>p.id===spec.target);const targetLoc=target.location??target.route[0].slice(0,3);const start=carrier.location??carrier.route[0].slice(0,3);const agent=common(clone(prototypes.missile),{...spec,name:`${spec.camp===RED?"红方":"蓝方"}${spec.type} ${spec.id.split("-").at(-1)}`,camp:spec.camp,route:[[...start,0],[...targetLoc,420]]},index);setVar(agent,"munition_type",spec.type);setVar(agent,"carrier_agent_id",spec.carrier);setVar(agent,"target_agent_id",spec.target);setVar(agent,"munition_status","mounted");setVar(agent,"targetlocation",[...targetLoc,1,0],"Location");for(const action of agent.axns??[]){for(const param of action.vardefs??[]){if(param.varKeyword==="TargetAgentId")param.varDefault=[spec.target];if(param.varKeyword==="TargetLoc_lon")param.varDefault=[String(targetLoc[0])];if(param.varKeyword==="TargetLoc_lat")param.varDefault=[String(targetLoc[1])];if(param.varKeyword==="TargetLoc_hgt")param.varDefault=[String(targetLoc[2])];}}
  const settings=JSON.parse(agent.missionableDynamics[0].dynSettings.pluginDefaultSettings);settings.dynSettings.missileConfigs.missile_type=spec.type;settings.dynSettings.targetState0={target_longitude:targetLoc[0],target_latitude:targetLoc[1],target_altitude:targetLoc[2]};agent.missionableDynamics[0].dynSettings.pluginDefaultSettings=JSON.stringify(settings);return agent;}

const all=[];let idx=1;for(const spec of platforms){if(spec.kind==="support")all.push(common(clone(prototypes.support),spec,idx++));else all.push(aircraft(spec,idx++));}for(const spec of ground)all.push(fixed(spec,idx++));for(const spec of weapons)all.push(weapon({...spec,camp:spec.id.startsWith("blue-")?BLUE:RED},idx++));
const weaponMap=new Map(weapons.map((w)=>[w.id,w]));
const instance=(a)=>{const w=weaponMap.get(a.entitySignature);return {agentKey:a.agentKey,agentDesc:a.agentDesc,waypoints:clone(a.waypoints),modelUrlSymbols:clone(a.modelUrlSymbols??[]),instanceName:a.agentName,asmParentPath:w?`${w.carrier}/${w.id}`:a.entitySignature,agentId:a.entitySignature,agentInstId:a.entitySignature,agentKeyword:a.agentKeyword,agentName:a.agentName,agentCamp:a.agentCamp,agentNameI18n:a.agentNameI18n,agentType:"Instagent",modelUrlSlim:a.modelUrlSlim??"",modelUrlFat:a.modelUrlFat??"",modelUrlPAK:a.modelUrlPAK??"",modelUrlMedium:a.modelUrlMedium??"",doctrines:[],iffcode:a.agentCamp===BLUE?"100000001":a.agentCamp===RED?"200000001":"000000000",clusterCodes:[],ncycles:a.ncycles,agentJetdsCodes:[],instanceNodeType:w?2:0,locatable:true,missionable:a.missionable,vardefs:clone(a.vardefs),varpool:clone(a.varpool)};};
const autoStartUavs=new Set(platforms.filter((p)=>p.kind==="uav").map((p)=>p.id));
const patternAgent=(a,order)=>{const w=weaponMap.get(a.entitySignature);return {agentKey:a.agentKey,agentId:a.entitySignature,instanceName:a.agentName,agentInstId:a.entitySignature,agentEntityId:a.entitySignature,agentLabel:`${a.agentCampName};${a.agentKeyword}`,agentNote:a.agentDesc,agentIcon:a.modelUrlSymbols?.[0]?.symbolName??"",asmParentPath:w?`${w.carrier}/${w.id}`:a.entitySignature,azimuth:0,speed0:autoStartUavs.has(a.entitySignature)?a.waypoints[0].wps[0].speed:0,iffcode:a.agentCamp===BLUE?"100000001":a.agentCamp===RED?"200000001":"000000000",clusterCodes:[],waypointsIndexActive:0,waypoints:clone(a.waypoints),ncycles:a.ncycles,order};};
const patternSig="pttn_contested_air_sead_s01";const patternAgents=all.map(patternAgent);
const exported=[{simulation:{simulationSig:"sostep_contested_air_sead_s01",simulationName:"S01 争夺制空与防空压制",simulationNameI18n:"S01 Contested Air and SEAD",simulationStatus:"Unstart",simulationRunType:"simulation",simulationNote:"35 个实例组成的双向空战、预警、电子干扰、防空压制和纵深打击想定。",simulationNoteI18n:"35-instagent contested-air, EW, interception, SAM, SEAD and strike scenario.",businessType:"1",runningPatterns:[{patternSigRef:patternSig,patternAgentUpdates:all.map((a)=>({patternAgentInstId:a.entitySignature,patternAgentInstWaypoints:[a.waypoints[0].wpsKey],patternAgentAzimuth:0}))}],formations:[],weatherModel:[],buildings:[],iconUrl:""},agentInstances:all.map(instance),agentRunningPatterns:[{patternSig,patternName:"S01 争夺制空与防空压制运行样式",patternNameI18n:"S01 Contested Air Running Pattern",patternNote:"蓝方预警、干扰、护航、SEAD 与红方预警、截击和 SAM 的双向闭环。",patternAgents,timelines:[]}],agents:all}];
const manifest={scenario:"S01 争夺制空与防空压制",counts:{total:35,platforms:11,ground:6,weapons:18},ids:{platforms:platforms.map((x)=>x.id),ground:ground.map((x)=>x.id),weapons:weapons.map((x)=>x.id)},parentPaths:Object.fromEntries(weapons.map((w)=>[w.id,`${w.carrier}/${w.id}`])),autoStartUavs:[...autoStartUavs],radars:ground.filter((g)=>g.sensor).map((g)=>g.id),electronicWarfare:["blue-ew-01"]};
fs.writeFileSync(outputPath,`${JSON.stringify(exported,null,2)}\n`);fs.writeFileSync(manifestPath,`${JSON.stringify(manifest,null,2)}\n`);console.log(`Generated ${outputPath}`);console.log(`Instances: ${all.length}`);
