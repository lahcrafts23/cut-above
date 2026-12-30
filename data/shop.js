// Who comes in, and what they ask for. Uses match the ones in the cutting plan.
export const PEOPLE=[['Aroha','#8a5a3c','#1d1412',1],['Bill','#e3b596','#c9c5bf',0],['Priya','#a06a45','#17100f',1],['Tama','#96623f','#231813',0],['June','#ecc4a8','#d8d3cc',2],['Sam','#d9a37f','#7a4a24',0],['Lin','#e2b48c','#15110f',2],['Mere','#7d4f34','#1b1211',2],['Joe','#e7bb9c','#a5622c',0],['Rose','#f0cdb4','#9a3c1e',1]];
export const ASK={
 steak:['I want a hot pan and a quick steak tonight.','Steaks on the barbecue, please. They have to be tender.','It’s our anniversary. What makes a really good steak?'],
 roast:['I’ve got the family round on Sunday. What’s good to roast?','I need a nice roast that carves well.','Something to put in the oven and slice at the table.'],
 curry:['I’m making a curry. What goes soft but doesn’t fall to bits?','What would you put in a curry that cooks for two hours?','A big pot of curry for my flatmates, please.'],
 slow:['It’s going in the slow cooker all day. What do you suggest?','I want a stew that sticks to your ribs.','Something cheap that gets better the longer it cooks.'],
 mince:['Have you got any mince? I’m making burgers.','I need mince for a big lasagne.','Some mince for a cottage pie, please.'],
 sausage:['Sausages for the barbecue, please.','The kids want sausages for tea. Got any?','Do you make your own sausages?'],
 smoke:['I’m making jerky. What have you got that’s lean?','I’ve built a smoker. What should I put in it?']};
export const SAY={3:['Perfect. That’s just what I was after.','You know your stuff!','Spot on, thank you.'],2:['That’ll do nicely.','Good choice, thanks.'],1:['Hmm, all right. I’ll give it a go.','If you say so…'],0:['No, that won’t work for me.','I don’t think that’s right.'],late:['Sorry, I can’t wait any longer.']};
// Everything in the shop starts basic and gets better one step at a time. Level 0 is what you start with, and each step is a bigger jump than the last.
export const TRACKS=[
 {id:'bench',n:'Bench',L:[['Planks on sawhorses','Your tray holds 8 portions.'],['Butcher’s block',70,'Your tray holds 14 portions, up from 8.'],['Steel bench',350,'One more portion from every piece you cut here. Your tray holds 24.'],['Marble-topped bench',1200,'Two more portions from every piece. Your tray holds 40.'],['Master’s bench',3500,'Four more portions from every piece. Your tray holds 70.']]},
 {id:'rail',n:'Hanging place',L:[['Rope over a beam','Holds one animal.'],['Chain hoist',90,'One more portion from every piece you take off the hook.'],['Overhead rail',420,'Two animals can hang at once, and one more portion from every piece.'],['Powered hoist',1400,'Two more portions from every piece. Three animals at once.'],['Full meat rail',4000,'Four more portions from every piece. Five animals at once.']]},
 {id:'cold',n:'Cold storage',L:[['Chilly bin and ice','Holds 6 portions.'],['Old fridge',80,'Holds 14 portions.'],['Walk-in chiller',500,'Holds 40 portions, and a whole skinned animal can hang inside to age.'],['Ageing racks',1300,'Holds 80 portions. Every cut in the chiller gains a star after a day.'],['Dry-ageing room',3800,'Holds 200 portions. Three whole animals can age, and aged animals give two more portions from every piece.']]},
 {id:'count',n:'Counter',L:[['Folding table','Shows 6 portions. Meat left out loses a star each day.'],['Wooden counter',60,'Shows 14 portions.'],['Glass display fridge',380,'Shows 30 portions and keeps them cold, so nothing goes off.'],['Marble display',1300,'Shows 70 portions. Two more customers a day.'],['Black and brass display',3800,'Shows 150 portions. Five more customers a day.']]},
 {id:'shell',n:'The building',L:[['Tin shed','Bare concrete and one light bulb.'],['Painted boards',120,'Customers pay 15% more.'],['White tiles',600,'Customers pay 40% more.'],['Green tiles',2000,'Customers pay 90% more.'],['Black tiles',5500,'Customers pay three times what they paid in the shed.']]}];
// Machines. You cannot sell mince or sausages until you own these and have made some.
export const MILLS=[
 {id:'mill',n:'Mince',L:[['No mincer','You cannot sell mince yet.'],['Hand mincer',120,'Makes mince: 1 portion of meat gives 1 of mince.'],['Electric mincer',480,'2 portions of meat give 3 of mince.'],['Shop mincer',1600,'1 portion of meat gives 2 of mince.'],['Big twin mincer',4500,'1 portion of meat gives 3 of mince.']]},
 {id:'stuff',n:'Sausages',L:[['No sausage filler','You cannot sell sausages yet. You need a mincer first.'],['Hand filler',220,'1 portion of mince gives 1 of sausages, and they sell for far more.'],['Upright filler',750,'2 portions of mince give 3 of sausages.'],['Water-powered filler',2400,'1 portion of mince gives 2 of sausages.'],['Sausage line',6000,'1 portion of mince gives 3 of sausages.']]}];
export const EDGE=[{id:'edge',n:'Keeping your edge',L:[['Straight from the box','Your knives are as sharp as the day you bought them.'],['Whetstone',50,'Cleaner cuts sell for 5% more.'],['Diamond stone and strop',240,'Your cuts sell for 15% more.'],['Wet grinder',900,'Your cuts sell for 40% more.'],['Hand-forged edges',3000,'Your cuts sell for 80% more.']]}];
export const HUNTING=[
 {id:'carry',n:'Getting them home',L:[['Your own back','You can carry one animal home from each hunt.'],['Game sled',160,'Drag two animals home from one hunt.'],['Quad bike',850,'Bring four home from one hunt.'],['Ute and trailer',3000,'Bring eight home from one hunt.']]},
 {id:'boots',n:'Boots',L:[['Work boots','Animals hear you coming.'],['Soft boots',60,'A third quieter.'],['Stalking boots',280,'Two thirds quieter.'],['Felt soles',1000,'Almost silent.']]},
 {id:'binos',n:'Glass',L:[['Your own eyes','You have to spot them yourself.'],['Binoculars',90,'Search the hill from a long way off.'],['Big binoculars',380,'Nearly twice as close again.'],['Spotting scope',1200,'Pick out a chamois on the far side of the valley.']]},
 {id:'rest',n:'Rifle rest',L:[['Your own arms','The rifle wobbles.'],['Bipod',130,'Half the wobble.'],['Carbon bipod',450,'About a quarter of the wobble.'],['Tripod and saddle',1500,'Almost rock steady.']]},
 {id:'scope',n:'Rifle scope',L:[['Old scope','Blurry past 80 m.'],['Better scope',200,'Half as close again, and steadier.'],['Long-range scope',800,'Twice as close as the old one.'],['Match scope',2600,'Three times as close. The best you can get.']]}];
// People you can hire. Each needs a rank first, so you learn the job before you hand it over.
export const STAFF=[
 {id:'shelf',n:'Mere',job:'Shelf hand',p:150,rank:100,d:'Carries your tray to the counter, puts the rest in the cold, and fills the gaps.'},
 {id:'cutter',n:'Tama',job:'Apprentice',p:400,rank:350,d:'Does the cutting jobs you have already done at three stars. The rest are still yours to learn.'},
 {id:'seller',n:'June',job:'Counter hand',p:700,rank:900,d:'Sells from the counter for you, at a little under your price.'},
 {id:'hunter',n:'Joe',job:'Hunter',p:1200,rank:1800,d:'Brings in an animal when there is nothing hanging.'},
 {id:'farmhand',n:'Rose',job:'Farmhand',p:1500,rank:1800,d:'Fills the water, feeds out and mends the fences. You still pay for the hay.'}];
