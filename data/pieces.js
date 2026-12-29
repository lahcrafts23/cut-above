// What you see once a piece is off the animal. id: the job that frees it.
// img = on its own, open = sliced on the board, on = [whole-animal picture, body parts to light up],
// bone = there is bone in it, so it takes a saw.
// later = the next jobs trim and slice it, so it is not cut open yet.
// labels = [x, y, text, side the text sits on], line = where to slice it, tell = how to know it from its neighbours.
const m=k=>['meat',k],neck={lesson:'neck',img:'i_neck',open:'loin_neck',bone:1,on:m(1),labels:[[.66,.3,'Head end','r'],[.24,.33,'Shoulder end','r'],[.47,.62,'Throat side','l']],line:[[.36,.2],[.4,.36],[.42,.56]],tell:'Bone right through the middle, with lots of small muscles packed round it.'};
export const PIECES={
 tender:{img:'i_tender',open:'loin_tender',on:['t_low',12],labels:[[.17,.5,'Thick end, by the hip','d'],[.8,.46,'Thin end, by the ribs','d']],line:[[.66,.41],[.66,.49],[.66,.58]],tell:'Small, soft and smooth. It is the only long strip that comes from inside the body.'},
 shoulder:{img:'s_out',on:m([2,3]),labels:[[.42,.07,'Shoulder blade, inside the top','r'],[.66,.52,'Point of the shoulder','r'],[.49,.85,'Fore shank','r']],tell:'Flat and wide, with the thin front leg on the end.'},
 loin:{img:'i_backstrap',open:'loin_backstrap',later:true,on:['noshoulder',5],labels:[[.1,.45,'Hip end','u'],[.5,.47,'Same thickness nearly all the way','d'],[.88,.5,'Neck end','u']],line:[[.7,.36],[.7,.48],[.7,.61]],tell:'The longest strip on the animal. One side has a shiny silver sheet.'},
 neckbone:neck,neckjoint:neck,
 flank:{img:'i_flank',open:'loin_flank',on:m(7),labels:[[.64,.45,'Side that met the ribs','r'],[.29,.7,'Side that met the back leg','d'],[.46,.35,'Thin and floppy all over','u']],line:[[.33,.55],[.47,.55],[.62,.55]],tell:'The thinnest piece. A floppy sheet with no bone and long threads you can see.'},
 ribs:{img:'i_ribs',open:'loin_ribs',on:m(4),labels:[[.3,.42,'Stripes left by the ribs','d'],[.5,.78,'Brisket, the thick bottom edge','u']],line:[[.6,.24],[.6,.5],[.6,.84]],tell:'Ridged like a washboard, where the ribs pressed into it.'},
 haunch:{img:'h_out',on:m([6,8,9,11]),labels:[[.5,.12,'Rump','r'],[.58,.42,'Knuckle','r'],[.36,.42,'Silverside','l'],[.38,.86,'Hind shank','r']],tell:'The biggest piece by far. The topside is round the back, on the inside of the leg.'},
 topside:{img:'i_topside',open:'loin_topside',on:['haunchin',10],labels:[[.5,.12,'Hip end','r'],[.46,.45,'One big, smooth muscle','r'],[.39,.76,'Knee end','r']],line:[[.27,.6],[.46,.64],[.66,.62]],tell:'The biggest smooth, round muscle in the leg. It comes off the inside of the thigh.'},
 rump:{img:'i_rump',open:'loin_rump',on:m(6),labels:[[.4,.28,'Cap of fat on the outside','u'],[.31,.72,'Tail end','l'],[.67,.42,'Hip end','d']],line:[[.42,.16],[.42,.36],[.42,.56]],tell:'Short, wide and curved, with fat on top. Several muscles meet in it.'},
 knuckle:{img:'i_knuckle',open:'loin_knuckle',on:m(9),labels:[[.45,.12,'Hip end','r'],[.55,.82,'Knee end','r'],[.5,.45,'Front of the thigh','r']],line:[[.36,.45],[.47,.42],[.6,.4]],tell:'Long and rounded, with no big silver sheet. A slice shows thin lines of gristle.'},
 silverside:{img:'i_silver',open:'loin_silver',on:m(8),labels:[[.42,.08,'Hip end','l'],[.54,.42,'Silver sheet','r'],[.67,.83,'Knee end','r']],line:[[.33,.5],[.5,.47],[.66,.44]],tell:'Longer and firmer than the topside, with silver on the outside and a coarser grain.'},
 shank:{img:'i_hshank',open:'loin_hshank',bone:1,on:m(11),labels:[[.72,.32,'Knee end, the meaty part','d'],[.21,.66,'Hock','l'],[.45,.5,'Tendon runs down here','d']],line:[[.46,.3],[.53,.42],[.62,.57]],tell:'One round bone in the middle, and lots of small muscles with white sinew between them.'},
 fshank:{img:'i_fshank',open:'loin_fshank',bone:1,on:m(3),labels:[[.48,.2,'Elbow end, the meaty part','r'],[.5,.85,'Wrist end','r']],line:[[.36,.38],[.48,.4],[.62,.38]],tell:'Like the back shank, but thinner and straighter.'}};
