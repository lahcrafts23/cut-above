// Everything a person might own. caps = what it lets them do. Steps ask for a cap; the kit in use at that step supplies it.
export const GEAR=[
['Knives',[
 ['hunt','Hunting knife','A fixed or folding knife with an 8 to 10 cm blade',['cut','gut']],
 ['skinner','Skinning knife','Short blade with a deep curve',['skin','cut']],
 ['gutter','Gutting knife or gut hook','A hook or blunt tip opens the belly without piercing the gut',['gut']],
 ['boning','Boning knife','Narrow 13 to 15 cm blade for joints and seams',['bone','cut']],
 ['butcher','Butcher or steak knife','Long, wide blade for slicing steaks and big pieces',['slice','cut']],
 ['fillet','Filleting knife','Thin, flexible blade for silverskin and fish',['trim','cut']],
 ['chef','Kitchen chef’s knife','Good all-round slicing at home',['slice']],
 ['paring','Paring knife','Small jobs and trimming',['trim']],
 ['spare','Spare or replaceable blades','Scalpel-type blades for a fresh edge in the field',['edge']]]],
['Sharpening',[
 ['steel','Honing steel or ceramic rod','Straightens the edge as you work',['hone']],
 ['stone','Whetstones','Coarse and fine stones for a new edge',['sharpen']],
 ['pocket','Pocket sharpener','Small enough to carry',['hone']],
 ['guided','Guided or electric sharpener','Holds the angle for you',['sharpen']]]],
['Saws',[
 ['bonesaw','Bone saw','For the breastbone, pelvis and shanks',['saw']],
 ['foldsaw','Folding saw','Light saw for the pack. Keep one just for meat',['saw']],
 ['cleaver','Cleaver','For chopping small bones on a solid block',['chop']],
 ['recip','Reciprocating saw with a clean meat blade','Quick splitting at home',['saw']]]],
['Hanging and moving',[
 ['gambrel','Gambrel','Bar that spreads and holds the hind legs',['hang']],
 ['hoist','Hoist or pulley','Lifts a whole animal safely',['lift']],
 ['rope','Rope or strop','Tie off, drag or hang',['rope']],
 ['hooks','Meat hooks','Hang quarters separately',['hang']],
 ['pack','Pack or meat frame','Carries boned-out meat on your back',['carry']],
 ['gamebags','Breathable game bags','Keeps flies and dirt off while air gets in',['bag']],
 ['tarp','Clean tarp or groundsheet','A clean place to put meat down',['clean']]]],
['Cooling',[
 ['chiller','Walk-in chiller','Holds a whole carcass at 0 to 4°C',['chill','age']],
 ['fridge','Spare fridge','Holds quarters or boned cuts on racks',['fridge','agecuts']],
 ['kfridge','Space in the kitchen fridge','Holds a few bagged cuts at a time',['fridge']],
 ['bin','Chilly bin and ice','Keeps meat cold for a day or two if you change the ice',['ice']],
 ['freezer','Chest freezer','Long storage at -18°C',['freeze']],
 ['fan','Fan','Moves air to dry the surface of the meat',['air']]]],
['Work space',[
 ['bench','Bench or table','Solid and at waist height',['bench']],
 ['board','Large cutting board','Wood or plastic, at least 40 cm long',['board']],
 ['trays','Trays and tubs','Keep good meat, trim and waste apart',['trays']],
 ['light','Headlamp or work light','You cut better when you can see',['light']],
 ['hose','Hose or running water','For cleaning gear, not soaking meat',['water']]]],
['Mincing, sausages and smoking',[
 ['mincer','Mincer','Hand or electric, with coarse and fine plates',['mince']],
 ['processor','Food processor','Chops small, cold batches',['chopmince']],
 ['stuffer','Sausage filler','Fills casings without air pockets',['stuff']],
 ['mixer','Stand mixer','Mixes sausage until sticky',['mix']],
 ['smoker','Smoker','Hot or cold smoking',['smoke']],
 ['dehydrator','Dehydrator','Jerky and biltong',['dry']],
 ['curechamber','Curing fridge','Holds about 13°C and 75% humidity for salami',['cure']],
 ['curesalt','Curing salt (cure no. 1 or 2)','Protects cured meat from botulism',['curesalt']]]],
['Measuring and packing',[
 ['scales','Kitchen scales','Needed for salt and cure',['weigh']],
 ['cureScale','0.1 g scales','Needed for curing salt',['weighfine']],
 ['thermo','Meat thermometer','The only sure way to check cold and cooked meat',['temp']],
 ['vac','Vacuum sealer','Best against freezer burn, and for ageing cuts',['vac']],
 ['bags','Freezer bags and wrap','Press the air out by hand',['wrap']],
 ['labels','Labels and marker','Cut, use and date',['label']]]],
['Safety and hygiene',[
 ['gloves','Disposable gloves','Thin rubber or nitrile',['gloves']],
 ['cutglove','Cut-resistant glove','For the hand that holds the meat',['cutglove']],
 ['apron','Apron','Washable or disposable',['apron']],
 ['sanitiser','Food-safe sanitiser or alcohol wipes','For knives and boards after washing',['sanitise']],
 ['cloths','Paper towels or clean cloths','Wipe instead of rinsing',['wipe']],
 ['firstaid','First aid kit','With a pressure bandage',['firstaid']],
 ['zips','String or cable ties','For the bung and gullet',['tie']]]]];
export const ITEMS=Object.fromEntries(GEAR.flatMap(g=>g[1]).map(([id,name,note,caps])=>[id,{id,name,note,caps}]));
// Best tool first for each job. alt = what to do with nothing suitable.
export const CAPS={
 gut:{best:['gutter','hunt','skinner','boning','paring'],alt:'Use any short, sharp knife with the edge facing up and two fingers guarding the tip.',want:'gutter'},
 skin:{best:['skinner','hunt','boning','chef','paring'],alt:'Use any sharp knife with a short blade, and pull with your fist more than you cut.',want:'skinner'},
 bone:{best:['boning','fillet','hunt','skinner','paring'],alt:'Use the narrowest sharp knife you have. A wide blade wastes meat around joints.',want:'boning'},
 slice:{best:['butcher','chef','fillet','boning','hunt'],alt:'Use your longest sharp knife and long strokes. Firm the meat up in the freezer for 30 minutes first.',want:'butcher'},
 trim:{best:['fillet','boning','paring','hunt','skinner','chef'],alt:'Use your sharpest small knife. Lift the silverskin and angle the edge up into it.',want:'fillet'},
 cut:{best:['hunt','boning','skinner','butcher','chef','paring'],alt:'You need a sharp knife for this step.',want:'hunt'},
 hone:{best:['steel','pocket'],alt:'Sharpen before you start, and swap to a second knife if it dulls. You can also touch it up on the unglazed ring under a ceramic mug.',want:'steel'},
 saw:{best:['bonesaw','foldsaw','recip'],alt:'Do not force a knife through bone. Work round it by cutting at the joints, which you can do for the whole carcass.',want:'bonesaw'},
 hang:{best:['gambrel','hooks','rope'],alt:'Work on a clean tarp or bench and turn the animal as you go, keeping skin side down.',want:'gambrel'},
 tie:{best:['zips','rope'],alt:'Pinch it shut and tie it in a knot, or use a strip of hide.',want:'zips'},
 bag:{best:['gamebags'],alt:'Use a clean cotton pillowcase or sheet. Never seal warm meat in plastic.',want:'gamebags'},
 carry:{best:['pack'],alt:'Without a frame, make more trips with lighter loads. Do not drag bare meat.',want:'pack'},
 clean:{best:['tarp','trays'],alt:'Use the animal’s own hide, hair side down, as a clean sheet.',want:'tarp'},
 board:{best:['board'],alt:'A clean plastic chilly bin lid works. Avoid glass, stone and steel, which ruin the edge.',want:'board'},
 mince:{best:['mincer','processor'],alt:'Chop ice-cold meat by hand with a big knife, or pay a listed homekill service provider to mince it.',want:'mincer'},
 stuff:{best:['stuffer'],alt:'Shape skinless sausages or patties by hand, or fill casings with a wide funnel.',want:'stuffer'},
 smoke:{best:['smoker'],alt:'Use a hooded barbecue with a small tray of wood chips, meat on the cool side.',want:'smoker'},
 dry:{best:['dehydrator'],alt:'Use an oven with the door slightly open and the fan on, checking the temperature.',want:'dehydrator'},
 curesalt:{best:['curesalt'],alt:'Without curing salt, stick to fresh sausages, hot smoking and jerky you heat first. Do not make salami or cold-smoked meat.',want:'curesalt'},
 weigh:{best:['scales','cureScale'],alt:'Do not guess salt or cure by the spoonful. Skip curing until you have scales.',want:'scales'},
 pack:{best:['vac','bags'],alt:'Wrap tightly in cling film, then foil.',want:'vac'},
 freeze:{best:['freezer'],alt:'Freeze in small flat packs so a kitchen freezer can keep up, or share it with your household or hunting party.',want:'freezer'},
 temp:{best:['thermo'],alt:'You cannot judge this by eye or touch. Buy a cheap probe before you rely on it.',want:'thermo'},
 cutglove:{best:['cutglove'],alt:'Keep your holding hand behind the edge at all times.',want:'cutglove'},
 gloves:{best:['gloves'],alt:'Cover any cuts, and wash your hands well before you eat, drink or touch your face.',want:'gloves'},
 clean2:{best:['sanitiser','hose'],alt:'Wash with hot water and detergent, then dry with a clean cloth.',want:'sanitiser'}};
export const START={bush:['hunt','gloves','rope','pack','gamebags'],home:['boning','chef','steel','board','bench','kfridge','freezer','bags','cloths','scales']};
export function tool(cap,kit){const c=CAPS[cap],have=c.best.filter(i=>kit.includes(i));return {have:have[0]&&ITEMS[have[0]],ideal:ITEMS[c.want],alt:have[0]?null:c.alt,better:have[0]!==c.want&&!have.includes(c.want)}}
// How the carcass is kept cold decides the hanging and ageing advice.
export function cooling(kit){return kit.includes('chiller')?'chiller':kit.includes('fridge')?'fridge':kit.includes('bin')?'bin':kit.includes('kfridge')?'kfridge':'none'}
// Which of your own tools fit a cut. Only what is ticked in My gear is ever offered in the game.
const SHAPE={bonesaw:'A saw is only for bone. In meat it tears, clogs and leaves bone dust behind.',cleaver:'It chops and splinters. This cut needs a blade you can steer.',butcher:'Too long and wide to steer here.',gutter:'The hook only opens skin. It cannot make this cut.',skinner:'The deep curve is for skin, and it wanders off the line here.',paring:'Too short to make this cut cleanly.',fillet:'It bends, so it wanders off the line.',boning:'Not the right shape for this cut.',hunt:'Not the right shape for this cut.'};
SHAPE.foldsaw=SHAPE.recip=SHAPE.bonesaw;SHAPE.chef=SHAPE.butcher;
const EDGES=GEAR[0][1].concat(GEAR[2][1]).map(i=>i[0]).filter(i=>i!=='spare');
export function choices(c,kit){const own=EDGES.filter(i=>kit.includes(i)),rank=[...new Set([c.best,...CAPS[c.cap].best.filter(i=>!c.no[i]),...Object.keys(c.ok),...CAPS[c.cap].best])],knife=c.cap==='saw'?null:own.find(i=>!['bonesaw','foldsaw','recip','cleaver'].includes(i)),best=rank.find(i=>own.includes(i))||knife||null;
 const ok={},no={};for(const i of own)if(i!==best){if(c.ok[i])ok[i]=c.ok[i];else if(c.no[i])no[i]=c.no[i];else if(CAPS[c.cap].best.includes(i))ok[i]='It can do the job if you go slowly.';else no[i]=SHAPE[i]}
 return{own,best,ok,no,why:best===c.best?c.why:best?(c.ok[best]||CAPS[c.cap].alt):''}}
export const canSaw=kit=>CAPS.saw.best.some(i=>kit.includes(i));
