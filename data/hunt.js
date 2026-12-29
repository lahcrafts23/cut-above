// The hunt. Gear to buy, what can be in front of you, and what each shot does.
export const HUNTGEAR=[{id:'boots',n:'Soft boots',p:60,d:'Quieter feet. The animals hear you later.'},{id:'binos',n:'Binoculars',p:110,d:'Search the hill from a long way off.'},{id:'rest',n:'Bipod',p:140,d:'The rifle wobbles half as much when you aim.'},{id:'scope',n:'Better scope',p:220,d:'A bigger, closer view for the shot.'}];
export const KNIVES=[['gutter',30,'Opens the belly without nicking the gut.'],['skinner',45,'Skins without cutting the hide or the meat.'],['boning',60,'The best knife for nearly every piece.'],['bonesaw',70,'Opens the chest and cuts through the neck.'],['fillet',85,'Takes silverskin off without wasting meat.'],['butcher',95,'Even steaks in one stroke.']];
// What you find on the ground.
export const SIGNS={
 fresh:{t:'Fresh tracks',say:'The edges are sharp and the bottom is still damp, so these are from this morning. The narrow end of the hoof points the way it walked. You turn to face that way.'},
 old:{t:'Old tracks',say:'The edges have crumbled and dirt has blown in. These are days old. Look for a fresher set.'},
 poo:{t:'Fresh droppings',say:'Shiny, dark and soft. They dry out and turn dull within a day, so the animals are close. Slow down from here.'}};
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
export const WHERE={deer:'Red deer, above the bush line',sheep:'Feral sheep, on the back faces',goat:'Wild goats, on the slips',pig:'Pig, on the scrub edge',cattle:'Wild cattle, on the river flats',tahr:'Tahr, up in the bluffs',chamois:'Chamois, on the high scree'};
