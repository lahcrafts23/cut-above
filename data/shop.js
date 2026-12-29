// Who comes in, and what they ask for. Uses match the ones in the cutting plan.
export const PEOPLE=[['Aroha','#8a5a3c','#1d1412',1],['Bill','#e3b596','#c9c5bf',0],['Priya','#a06a45','#17100f',1],['Tama','#96623f','#231813',0],['June','#ecc4a8','#d8d3cc',2],['Sam','#d9a37f','#7a4a24',0],['Lin','#e2b48c','#15110f',2],['Mere','#7d4f34','#1b1211',2],['Joe','#e7bb9c','#a5622c',0],['Rose','#f0cdb4','#9a3c1e',1]];
export const ASK={
 steak:['I want a hot pan and a quick steak tonight.','Steaks on the barbecue, please. They have to be tender.','It’s our anniversary. What makes a really good steak?'],
 roast:['I’ve got the family round on Sunday. What’s good to roast?','I need a nice roast that carves well.','Something to put in the oven and slice at the table.'],
 curry:['I’m making a curry. What goes soft but doesn’t fall to bits?','What would you put in a curry that cooks for two hours?','A big pot of curry for my flatmates, please.'],
 slow:['It’s going in the slow cooker all day. What do you suggest?','I want a stew that sticks to your ribs.','Something cheap that gets better the longer it cooks.'],
 mince:['I’m making burgers. What would you mince for me?','I need mince for a big lasagne.','What’s good for mince, so I don’t waste the best cuts?'],
 sausage:['I’m making my own sausages. What should I use?','I’ve bought a sausage filler. What goes in it?'],
 smoke:['I’m making jerky. What have you got that’s lean?','I’ve built a smoker. What should I put in it?']};
export const SAY={3:['Perfect. That’s just what I was after.','You know your stuff!','Spot on, thank you.'],2:['That’ll do nicely.','Good choice, thanks.'],1:['Hmm, all right. I’ll give it a go.','If you say so…'],0:['No, that won’t work for me.','I don’t think that’s right.'],late:['Sorry, I can’t wait any longer.']};
// Everything in the shop starts basic and gets better one step at a time. Level 0 is what you start with.
export const TRACKS=[
 {id:'bench',n:'Bench',L:[['Planks on sawhorses','Your tray holds 8 portions.'],['Butcher’s block',70,'A solid maple block. Your tray holds 14 portions.'],['Steel bench',350,'One more portion from every piece you cut here. Your tray holds 20.']]},
 {id:'rail',n:'Hanging place',L:[['Rope over a beam','Holds one animal.'],['Chain hoist',90,'Lifts the animal to the right height, so you save one more portion from every piece you take off it.'],['Overhead rail',420,'Two animals can hang at once.']]},
 {id:'cold',n:'Cold storage',L:[['Chilly bin and ice','Holds 6 portions.'],['Old fridge',80,'Holds 14 portions.'],['Walk-in chiller',500,'Holds 40 portions, and a whole skinned animal can hang inside to age.'],['Ageing racks',900,'Holds 60 portions. Every cut in the chiller gains a star after a day.']]},
 {id:'count',n:'Counter',L:[['Folding table','Shows 6 portions. Meat left out loses a star each day.'],['Wooden counter',60,'Shows 14 portions. Meat left out still loses a star each day.'],['Glass display fridge',380,'Shows 30 portions and keeps them cold, so nothing goes off.']]},
 {id:'shell',n:'The building',L:[['Tin shed','Bare concrete and one light bulb.'],['Painted boards',120,'A sealed floor, proper lights and a window. Customers pay 10% more.'],['White tiles',600,'Tiled walls and floor that wash down clean. Customers pay 25% more.']]}];
// People you can hire. Each needs a rank first, so you learn the job before you hand it over.
export const STAFF=[
 {id:'shelf',n:'Mere',job:'Shelf hand',p:150,rank:100,d:'Carries your tray to the counter, puts the rest in the cold, and fills the gaps.'},
 {id:'cutter',n:'Tama',job:'Apprentice',p:400,rank:350,d:'Does the cutting jobs you have already done at three stars. The rest are still yours to learn.'},
 {id:'seller',n:'June',job:'Counter hand',p:700,rank:900,d:'Sells from the counter for you, at a little under your price.'},
 {id:'hunter',n:'Joe',job:'Hunter',p:1200,rank:1800,d:'Brings in an animal when there is nothing hanging.'}];
