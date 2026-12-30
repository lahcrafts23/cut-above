// Your own farm. Every step costs more than the last and does more for it.
export const FARM=[
 {id:'land',n:'Land',L:[['No land','You have nowhere to keep animals.'],['One paddock',900,'Room for four animals of one kind.'],['Two paddocks',2200,'Five in each, and a different kind in each if you like.'],['Three paddocks',4800,'Seven in each.'],['Four paddocks',9500,'Ten in each. A proper farm.']]},
 {id:'fence',n:'Fences',L:[['Old wire','Breaks every few days.'],['Post and wire',250,'Lasts twice as long.'],['Post and rail',900,'Lasts four times as long.'],['Electric',2600,'Hardly ever needs you.']]},
 {id:'water',n:'Water',L:[['Buckets','Fill them every day.'],['Trough',200,'Fill it every three days.'],['Big trough',750,'Fill it once a week.'],['Piped water',2200,'Fills itself.']]},
 {id:'barn',n:'Hay',L:[['A lean-to','Keeps 10 bales dry.'],['Hay shed',300,'Keeps 30 bales, and a feed lasts three days.'],['Hay barn',1100,'Keeps 80 bales, and a feed lasts five days.'],['Feed-out wagon',2800,'Keeps 200 bales, and feeds out for you.']]}];
// What the stock agent sells. p: price of a young one. days: how long until it is grown. hay: bales for each feed. born: chance of young each day.
export const STOCK={
 goat:{p:60,days:3,hay:.4,born:.16,young:['kid','kids']},
 sheep:{p:75,days:3,hay:.4,born:.16,young:['lamb','lambs']},
 pig:{p:110,days:4,hay:.6,born:.20,young:['piglet','piglets']},
 deer:{p:190,days:5,hay:.6,born:.10,young:['fawn','fawns']},
 cattle:{p:380,days:6,hay:1.2,born:.08,young:['calf','calves']}};
export const NAMES={goat:['Nanny','Billy'],sheep:['Ewe','Ram'],pig:['Sow','Boar'],deer:['Hind','Stag'],cattle:['Heifer','Bull']};
export const BALE=6;
// What people pay you to cut up an animal of their own.
export const FEE={goat:260,sheep:280,chamois:320,pig:340,deer:360,tahr:360,cattle:640};
// How well known you have to be before they bring you one.
export const KNOWN=30;
