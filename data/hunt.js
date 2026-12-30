// The hunt. Gear to buy, what can be in front of you, and what each shot does.
// Every animal on the hill. n: female, male. land: where it lives. mob: how many females keep together. pts: what it scores. print: size, width, gap and splay of a hoof print.
export const BEASTS={
 deer:{n:['Red hind','Red stag'],land:'edge',mob:[2,4],pts:[45,80],size:.0122,foot:0,graze:2.05,tint:[[1.35,1.8,2.0],[1.12,1.5,1.7]],print:[.064,7.5,1.5,.13],mark:'Two long, slim toes with pointed tips, about as long as your finger.'},
 tahr:{n:['Tahr nanny','Bull tahr'],land:'high',mob:[3,5],pts:[55,110],size:.0110,foot:13.5,graze:1.6,tint:[[2.6,3.0,3.1],[3.2,3.9,4.2]],print:[.054,9.5,2,.05],mark:'Two blunt, square toes set wide apart, dug in deep on the slope.'},
 chamois:{n:['Chamois doe','Chamois buck'],land:'steep',mob:[2,3],pts:[60,100],size:.0092,foot:5,graze:1.8,tint:[[2.6,3.2,3.6],[2.2,2.7,3.0]],print:[.050,6.5,3.5,.04],mark:'Two narrow toes that never touch, with a clear strip of dirt between them.'},
 goat:{n:['Nanny goat','Billy goat'],land:'steep',mob:[2,4],pts:[20,40],size:.0092,foot:10,graze:1.7,tint:[[1.1,1.0,.9],[.75,.72,.70]],print:[.048,9.5,1,.02],mark:'Two rounded, stubby toes. The whole print is nearly square.'},
 pig:{n:['Wild sow','Wild boar'],land:'bush',mob:[1,2],pts:[40,90],size:.0098,foot:27,graze:.62,tint:[[.30,.27,.25],[.17,.17,.19]],print:[.050,9.5,2,.18],mark:'Two round toes, with two small dents out wide behind them. The dirt beside it has been rooted up.'},
 sheep:{n:['Feral ewe','Feral ram'],land:'open',mob:[3,5],pts:[15,45],size:.0092,foot:16.5,graze:1.35,tint:[[1.1,1.1,1.1],[.95,.92,.86]],print:[.044,8.5,.8,.02],mark:'Two small toes close together, blunt at the front.'},
 cattle:{n:['Wild cow','Wild bull'],land:'flat',mob:[2,3],pts:[35,95],size:.0150,foot:11.4,graze:1.2,tint:[[2.2,2.2,2.2],[1.5,1.4,1.4]],print:[.10,13,1.5,.05],mark:'Two wide, round toes, as big as your palm.'}};
// Where you can hunt. p: price, pts: hunting points you need first. kinds: what lives there. big: how much bigger they grow. soon: not open yet.
// land: hill and bump = how steep, bush = more or less of it, tint and tuft = colour of the ground and the grass, snow = how far up the hill it starts (0 to 1).
export const HOME={id:'home',n:'Home hill',d:'A bit of everything, close to the shop.',kinds:['deer','tahr','chamois','goat','pig','sheep','cattle'],big:1,land:{}};
export const AREAS=[HOME,
 {id:'edge',n:'Farm edge',p:200,pts:100,d:'Easy walking, and animals that are used to farm noise.',kinds:['goat','sheep','pig'],next:'rabbits, hares and possums',big:1.08,land:{hill:.45,bump:.7,bush:-.07,tint:[.78,.98,.62],tuft:[.80,.98,.66]}},
 {id:'gully',n:'Bush gullies',p:600,pts:350,d:'Thick bush. You will hear them before you see them.',kinds:['pig','goat','deer'],next:'wallabies',big:1.14,land:{hill:1.15,bump:1.5,bush:.24,tint:[.80,.92,.72],tuft:[.78,.95,.70],fog:[.66,.74,.76]}},
 {id:'wet',n:'Wetland',soon:'ducks, geese and swans'},
 {id:'beech',n:'Beech forest',p:1500,pts:900,d:'Tall trees, soft ground and big stags.',kinds:['deer','deer','pig'],next:'fallow and sika deer',big:1.22,land:{hill:.85,bump:.8,bush:.20,tint:[.92,.87,.74],tuft:[.96,.90,.76],fog:[.74,.77,.76]}},
 {id:'high',n:'High country',p:3200,pts:1800,d:'Wide open tussock. They can see you from a long way off.',kinds:['cattle','sheep','deer'],big:1.28,land:{hill:1.3,bump:.6,bush:-.16,tint:[1.08,1.02,.84],tuft:[1.10,1.03,.82]}},
 {id:'alps',n:'Southern Alps',p:6500,pts:3500,d:'Steep, cold and snowy. The best tahr and chamois in the country.',kinds:['tahr','chamois'],big:1.35,land:{hill:1.75,bump:1.6,bush:-.12,tint:[.92,.93,.92],tuft:[1.02,.98,.80],fog:[.76,.81,.88],snow:.50}},
 {id:'aus',n:'Australian outback',soon:'kangaroos, emus and crocodiles'},{id:'usa',n:'North America',soon:'elk, moose, bison and black bears'},{id:'africa',n:'African plains',soon:'zebras, wildebeest and buffalo'},{id:'exotic',n:'Exotic',soon:'giraffes, elephants and polar bears'}];
export const KNIVES=[['gutter',30,'Opens the belly without nicking the gut.'],['skinner',45,'Skins without cutting the hide or the meat.'],['boning',60,'The best knife for nearly every piece.'],['bonesaw',70,'Opens the chest and cuts through the neck.'],['fillet',85,'Takes silverskin off without wasting meat.'],['butcher',95,'Even steaks in one stroke.']];
// How old a sign is, from the look of it. The age is only spelled out on full help.
export const SIGNS={
 fresh:{look:'The edges are sharp and the bottom is still damp.',age:'It is from this morning. The narrow end points the way it walked.'},
 old:{look:'The edges have crumbled, and dirt and dry grass have blown in.',age:'It is days old. Nothing is at the end of this one.'},
 poo:{look:'They are shiny, dark and soft.',age:'They are fresh. They turn dry and dull within a day.'}};
// Shots you should never have taken. The hunt ends there.
export const BAD={
 skyline:{t:'No hill behind it',say:'There was only sky behind your shot. A bullet that misses, or goes straight through, can travel for kilometres. Move until there is a hill behind the animal.'},
 person:{t:'Stop. There is someone there',say:'Another hunter was in your line of fire. Look past the animal, and to both sides, before you even think about the trigger. When you see someone, unload and let them know you are there.'},
 two:{t:'You hit two animals',say:'The bullet went through the first and wounded the one behind. Wait until yours is standing alone.'}};
// Where the shot landed. lost = jobs you no longer get, because that meat is ruined.
export const SHOTS={
 clean:{q:3,t:'Clean shot',say:'Heart and lungs, just behind the front leg. It dropped almost straight away, and hardly any meat is spoiled.',lost:[]},
 front:{q:2,t:'Too far forward',say:'You hit the shoulder. It went down fast, but the front leg is full of blood and bone chips.',lost:['shoulder','fshank']},
 high:{q:2,t:'Too high',say:'You hit the back, right through the best meat on the animal.',lost:['loin','tender']},
 neck:{q:2,t:'Neck shot',say:'It dropped on the spot, but the neck is a small, moving target. A few centimetres out and you wound it badly. Aim for the heart and lungs. The neck meat is ruined.',lost:['neck']},
 gut:{q:1,t:'Too far back',say:'You hit the gut. It ran, and you had to track it and finish it with a second shot. Stomach juice has spoiled the meat inside. This is the shot every hunter tries hardest to avoid.',lost:['tender','flank']},
 rear:{q:1,t:'Much too far back',say:'You hit the back leg. It ran, and you had to track it and finish it with a second shot. The biggest piece of meat is ruined.',lost:['topside','silverside','rump']},
 leg:{q:0,t:'Too low',say:'You hit a leg and it ran off. You followed the blood until dark and did not find it. A wounded animal is worse than a miss. If you are not steady, do not shoot.'},
 miss:{q:0,t:'Missed',say:'It is gone. Get closer next time, and squeeze when the cross is settled.'}};
