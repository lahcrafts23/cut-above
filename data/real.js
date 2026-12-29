// Real photos (img/real/<id>.webp, made by tools/real.py). t = short name, see = what to notice, animal = set when it is not a deer.
const W='https://commons.wikimedia.org/wiki/File:',L='https://creativecommons.org/licenses/';
const lic={by2:['CC BY 2.0',L+'by/2.0/'],by3:['CC BY 3.0',L+'by/3.0/'],by4:['CC BY 4.0',L+'by/4.0/'],sa2:['CC BY-SA 2.0',L+'by-sa/2.0/'],sa3:['CC BY-SA 3.0',L+'by-sa/3.0/'],sa4:['CC BY-SA 4.0',L+'by-sa/4.0/'],pd:['Public domain','']};
const p=(t,see,title,file,by,l,x)=>({t,see,title,url:W+file,by,lic:lic[l][0],lurl:lic[l][1],...x});
export const REAL={
 whole:p('Whole deer','A small red brocket deer from South America, but built the same as ours. Find the shoulder, the line of the ribs, the soft belly and the big back leg before you cut anything.','Mazama americana, figure 1','Mazama_americana_(10.3897-zookeys.958.50300)_Figure_1.jpg','A. Cifuentes-Rincón and others','by4'),
 gutroe:p('Insides coming out','A roe deer on its side. The round, pale bags are the stomach. They stay in one piece because nothing has nicked them.','Roe deer hunt','Roe_deer_hunt.jpg','Averater','sa3'),
 gutin:p('Reaching up inside','A white-tailed deer on its back. The big grey bag with veins is the stomach, still whole. The arm is reaching past it, up into the chest.','Field dressing a deer 23','Field_dressing_a_deer_23.jpg','MJCdetroit','sa3'),
 heart:p('Belly emptied','The belly is open and the insides are out. The dark red lump in the hunter’s hand is the heart.','Field dressing a deer 2','Field_dressing_a_deer_2.jpg','MJCdetroit','sa3'),
 hung:p('Hung to cool','The belly hangs open so air can get in and cool the meat. An old photo, so the colours have faded.','Buck deer hanging to cool and age, Moose River Plains','BUCK_DEER_HANGING_TO_COOL_AND_AGE_EARLY_IN_THE_HUNTING_SEASON_AT_MOOSE_RIVER_PLAINS_IN_THE_ADIRONDACK_FOREST..._-_NARA_-_554676.jpg','Anne LaBastille','pd'),
 skinned:p('Hide off','A fallow deer hung by the back legs. The dark red is muscle. The pale, shiny sheets are the thin covering over it, which looks blue or white in the light.','Hunters skinning Dama dama, Sweden 01','Hunters_skinning_Dama_dama_Sweden_01.png','DK WAI','by3',{blur:true}),
 neck:p('Neck, cut off the bone','Left, the neck bones with most of the meat gone. Right, the meat, in small rough pieces. Neck never comes off neatly, and that is fine for mince and curry.','Chop neck meat of venison 01','Chop_neck_meat_of_venison-01.jpg','kteague','by2'),
 shoulder:p('Shoulder meat','Shoulder off the bone. It comes in thin, uneven pieces, with pale, shiny skin still on some of them.','Raw venison shoulder meat, 2012','Raw_venison_shoulder_meat,_2012.jpg','Gloria Cabada-Leman','by2'),
 joints:p('Pieces on the board','Venison pieces on the bench. Fresh venison is this dark, much darker than beef.','Viande de cervidé','Viande_de_cervid%C3%A9.JPG','Lesyeuxpourvoir','sa3'),
 slices:p('Thin slices','Venison escalopes. The meat is fine, dark and very lean. The pale shiny patches are bits of silverskin you would trim off.','Venison escalope raw','Venison_escalope_raw.jpg','Kueued','sa4'),
 steaks:p('Steaks','Thick venison steaks with every bit of silverskin gone. Look at the cut ends to see the fine grain.','Venison Steaks','Venison_Steaks.jpg','FotoosVanRobin','sa2'),
 goatskin:p('Hide peeling down','A goat hung by the back legs with the hide peeled halfway. A deer’s hide comes down the same way.','Skinning of a goat','Skinning_of_a_goat.jpg','Annetlekuru','sa4',{animal:'Goat'}),
};
// Guide steps, as stage.step (counted from 0).
export const STEP={'check.1':['whole'],'gut.1':['gutin'],'gut.2':['gutin'],'gut.3':['gutroe','heart'],'gut.6':['hung'],'skin.1':['goatskin','skinned'],'skin.3':['skinned'],'break.1':['shoulder'],'break.3':['neck'],'seam.5':['slices'],'pack.0':['joints']};
// Cutting jobs and their lessons.
export const JOB={belly:['gutin','heart'],gutout:['gutin','gutroe','heart'],hide:['goatskin','skinned'],shoulder:['shoulder'],boneout:['shoulder'],neck:['neck'],silver:['slices','steaks'],steak:['steaks','slices']};
