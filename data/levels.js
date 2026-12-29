// Nine levels. learn: [heading, text, image?]. rounds: pools the game draws from.
// q: [question,[right,wrong,wrong],why]  line: key in LINES  find: part ids to tap on an image  order: steps in order  angle: [knife,lo,hi,why]
const q=(q,o,why)=>({k:'quiz',q,o,why}),line=id=>({k:'line',id}),find=(img,part,name)=>({k:'find',img,part,name}),order=(name,list)=>({k:'order',name,list}),angle=(name,lo,hi,why)=>({k:'angle',name,lo,hi,why});
export const LEVELS=[
{n:1,name:'The basics',sum:'Knives, grip, hygiene and words',learn:[
 ['Three knives do nearly everything','A short curved knife for skinning, a narrow boning knife for joints and seams, and a long knife for slicing. If you only have one, choose a sharp 10 cm fixed blade.'],
 ['How to hold it','For slicing, pinch the blade where it meets the handle and wrap your fingers round. For heavy downward cuts, hold it like a dagger with your thumb closed over the end. Never put your finger along the back of a wet blade.'],
 ['Where your other hand goes','Behind the edge, always. Pull meat away from the cut with your fingertips or a hook. A cut-resistant glove goes on this hand. It resists slicing but will not stop a stab.'],
 ['Clean and dirty','Hide, gut and ground are dirty. Skinned meat is clean. Wash your hands and knife each time you move from dirty to clean.'],
 ['Words you will meet','Silverskin: the shiny, tough sheet on a muscle. Seam: the natural gap between two muscles. Grain: the direction the fibres run. Primal: a big first cut, such as a shoulder. Bung: the back end of the gut. Pluck: the heart, lungs and liver.']],rounds:[
 q('Your knife slips off the bench. What do you do?',['Step back and let it fall','Catch it by the handle','Block it with your boot'],'A falling knife has no handle. Pick it up, wash it, and carry on.'),
 q('Which knife is most likely to hurt you?',['A blunt one','A freshly sharpened one','A small one'],'You push harder with a blunt knife, so it goes further when it slips.'),
 q('Which hand wears the cut-resistant glove?',['The one holding the meat','The one holding the knife','Either, it makes no difference'],'Your holding hand is the one near the edge.'),
 q('What is silverskin?',['A tough, shiny sheet on the muscle','A thin layer of fat','The inside of the hide'],'It does not soften when cooked, so take it off steaks.'),
 q('What does “across the grain” mean?',['Cutting through the fibres so they end up short','Cutting in line with the fibres','Cutting at the edge of the fat'],'Short fibres are easy to chew. The same steak cut along the grain is stringy.'),
 q('You have been skinning and now need to touch the backstrap. What first?',['Wash your hands and knife','Wipe the knife on your apron','Nothing, it is the same animal'],'Hair and hide carry most of the germs that end up on meat.'),
 q('What is a seam?',['The natural gap between two muscles','A cut made by a saw','The line where meat meets bone'],'You can open most seams with your fingers and only the tip of the knife.'),
 q('What is the best way to move with a knife in your hand?',['Point down, at your side, blade facing back','Held out in front of you','Tucked under your arm'],'Better still, put it in its sheath.'),
 q('You only have room for one knife in the bush. Which one?',['A sharp fixed blade of about 10 cm','A cleaver','A 25 cm slicing knife'],'It can gut, skin and take a deer apart at the joints.'),
 q('What do you do with a cut on your hand before you start?',['Cover it with a waterproof plaster and a glove','Leave it open so it dries','Rinse it in the creek'],'It protects you from the animal, and the meat from you.')]},
{n:2,name:'Knife care',sum:'Angles, stones, honing and storage',learn:[
 ['What sharp really means','An edge is two flat sides meeting at a point. Dull means the point is bent over or worn round. A steel straightens a bent one. Only a stone fixes a worn one.'],
 ['Hold one angle','Set the knife flat, then lift the back. Boning and hunting knives like about 15 to 20° on each side. Keep the angle the same for every stroke. That matters more than the exact number.'],
 ['On the stone','Start coarse, around 400 to 1000 grit. Stroke one side until you feel a tiny rough lip, called a burr, along the whole other side. Swap sides and do the same. Then repeat on a fine stone, around 3000 or higher, with light pressure.'],
 ['Steel it as you work','Three or four light strokes a side, at the same angle, every few minutes. If steeling no longer helps, go back to the stone.'],
 ['Cleaning and storing','Wash by hand, dry at once, and store it dry in a rack or roll. Leather sheaths hold damp, so do not store a knife in one. A thin wipe of food-safe oil keeps carbon steel from rusting.']],rounds:[
 angle('a boning knife',15,20,'Sharp enough for seams, tough enough to brush past bone.'),angle('a filleting knife',12,17,'A finer edge glides, but it needs touching up more often.'),angle('a skinning knife',17,22,'Hide dulls a thin edge quickly.'),angle('a cleaver',25,30,'A wide angle survives hitting bone.'),
 q('What does a steel do?',['Straightens a bent edge','Grinds a new edge','Polishes the sides of the blade'],'It removes almost no metal.'),
 q('How do you know one side is finished on the stone?',['There is a burr along the whole other side','The blade looks shiny','You have done twenty strokes'],'The burr proves you have reached the very edge.'),
 order('Sharpen a dull knife',['Soak or oil the stone and stop it sliding','Work side one on the coarse stone until a burr forms','Work side two until the burr moves across','Repeat both sides on the fine stone with light strokes','Wipe it clean and test it on paper']),
 q('How do you test the edge safely?',['Slice a sheet of paper','Run a thumb along it','Press it on your nail'],'Where it snags, it is still dull.'),
 q('Which board is kindest to an edge?',['Wood or soft plastic','Glass','Stainless steel'],'Hard surfaces fold the edge over in a few strokes.'),
 q('Where should you not leave a dirty knife?',['In a sink of soapy water','On the board beside you','In a rack'],'Someone will reach in and find it.')]},
{n:3,name:'Know the animal',sum:'Bones, joints and muscles',learn:[
 ['The frame','The spine carries everything. Thirteen pairs of ribs hang from it. The hind legs join at the pelvis with a ball joint.','bones'],
 ['The front leg is not joined on','No bone connects the shoulder to the body. Only muscle holds it, so it comes off with a knife alone.','meat'],
 ['The back','The backstrap lies along the top of the ribs, on each side of the spine. The tenderloin is underneath, inside the body.','back'],
 ['The haunch','Four main pieces: rump on top, silverside at the back, knuckle at the front, topside on the inside.','haunch'],
 ['Hard work makes tough meat','Legs, neck and shoulder work all day, so they are tougher and tastier. The back does little, so it is tender.','meat'],
 ['Inside','The stomach is the biggest thing in there and sits right behind the belly wall. The liver sits against the diaphragm, with the lungs and heart in front of it.','organs']],rounds:[
 find('meat',2,'shoulder'),find('meat',5,'backstrap'),find('meat',1,'neck'),find('meat',7,'flank'),find('meat',6,'rump'),find('meat',8,'silverside'),find('meat',9,'knuckle'),find('meat',11,'hind shank'),find('meat',3,'fore shank'),find('meat',4,'ribs'),find('haunch',9,'knuckle'),find('haunch',8,'silverside'),find('haunchin',10,'topside'),find('organs',19,'stomach'),find('organs',23,'heart'),
 q('What holds the shoulder onto the body?',['Only muscle','A ball joint','A hinge joint like the knee'],'That is why it lifts away with a few slices.'),
 q('Where is the tenderloin?',['Inside the body, under the spine','On top of the ribs','Inside the haunch'],'Take it out early, before it dries.'),
 q('Which cut works least and is most tender?',['Backstrap','Neck','Shank'],'Muscles that move and hold the animal up get tough.')]},
{n:4,name:'Inspection and gutting',sum:'Healthy or not, and a clean gut',learn:[
 ['Before you cut','Make sure you are outside poison areas, and that the deer looked and acted healthy.','skin'],
 ['Edge up, shallow, fingers guarding','Lift the belly wall away from the stomach. Two fingers hold it up while the blade runs between them.','belly'],
 ['What you should see','A large, pale stomach. A dark, smooth liver with sharp edges. Pink, spongy lungs unless the shot hit them.','opened'],
 ['TB signs in deer','Look at the glands behind the throat and where the windpipe meets the lungs. Swelling, or cream, green or gritty white pus, means stop.','organs'],
 ['If you nick the gut','Do not rinse. Block the hole, finish pulling the gut out, then cut away all soiled meat with a clean knife.','gutted']],rounds:[
 line('belly'),line('breast'),order('Gut the deer',['Check the animal and put gloves on','Free the bung and tie it off','Open the belly with the edge facing up','Cut the diaphragm and windpipe','Pull everything out in one piece','Wipe it dry and prop it open to cool']),
 q('Some stomach contents spill on the meat. What do you do?',['Cut away the soiled meat with a clean knife','Rinse it well with creek water','Wipe it and carry on'],'Water spreads germs across clean meat.'),
 q('The glands behind the throat are full of yellow pus. What do you do?',['Stop, leave it there, wash, and call OSPRI','Cut the glands out and keep the rest','Cook the meat for longer'],'That is a classic sign of bovine TB, and you can catch it.'),
 q('Can you eat the liver of a wild deer in New Zealand?',['MPI advises against it','Yes, if it is a good colour','Yes, if you cook it through'],'Some poisons build up in the liver and kidneys, and cooking does not remove them.'),
 q('Why tie off the bung?',['To keep droppings off the haunches','To help blood drain','To make skinning easier'],'It gets pulled through the pelvis, right past your best meat.'),
 q('Where do you check for poison areas?',['DOC’s pesticide summaries','The gun shop','You can tell by the smell of the meat'],'Check before every trip, as areas and dates change.'),
 q('Which way does the edge face when you open the belly?',['Up, away from the gut','Down, towards the gut','Sideways'],'An edge facing up cuts skin and lifts away from the stomach.'),
 find('opened',19,'stomach'),q('Why leave the head and upper neck behind?',['TB is most often found there','It attracts flies','It is against the law to move it'],'OSPRI recommends it, and you carry less weight.')]},
{n:5,name:'Skinning and chilling',sum:'Clean hide off, meat cold fast',learn:[
 ['Fist, not knife','Pull down with one hand and push your fist in behind the hide. Cut only where it sticks, with the edge towards the hide.','skinning'],
 ['Hair is the enemy','Always cut hide from the inside out. Cutting through from the hair side scatters hair over the meat.','skinning'],
 ['Cold, and soon','Keep the carcass between 0 and 7°C. The haunch is the thickest part, so it is the last to cool and the first to spoil.','meat'],
 ['Then wait','Muscles stiffen after death. Boning out steak cuts too early makes them tough. Give it about a day in the cold.','meat'],
 ['No chiller?','Break it into quarters or bone it, and use a spare fridge, or a chilly bin with fresh ice twice a day. If you cannot keep it cold, do not try to age it.','hind']],rounds:[
 line('hide'),order('Skin a hanging deer',['Hang it by the hind legs','Cut round the hocks and down the inside of the legs','Pull the hide off the haunches and cut the tail bone','Fist the hide down the back and sides','Pull out the front legs','Cut the hide free at the neck']),
 q('What temperature range should a carcass be kept in?',['0 to 7°C','8 to 12°C','Below -5°C'],'Colder than 0°C freezes it, and frozen meat does not age.'),
 q('Which way do you turn the edge when skinning?',['Towards the hide','Towards the meat','It does not matter'],'A nick in the hide costs you less than a slice in the meat.'),
 q('You have only a chilly bin. What is the best plan?',['Quarter it, keep it above the meltwater, and renew the ice twice a day','Fill the bin with water and ice, and sink the meat in it','Leave the deer whole and lay ice on top'],'Soaked meat goes pale and spoils sooner. Smaller pieces cool faster.'),
 q('It is 18°C and you have no way to cool the deer. What do you do?',['Get it on ice or into a fridge within a few hours','Hang it overnight in the shed','Leave the skin on to keep it fresh'],'At that temperature meat can spoil by morning.'),
 q('Which part spoils first if cooling is slow?',['Deep in the haunch by the bone','The backstrap surface','The fore shank'],'Hunters call it bone sour.'),
 q('The surface is dry and dark after five days at 3°C, and smells clean. What does it mean?',['It is fine, just trim it','It is rotten','It has frozen'],'A dry skin is normal. Slime and a sour smell are not.'),
 q('How do you get hairs off the meat?',['Pick them off or lift them with a damp cloth','Hose the carcass down','Scrape them with the knife edge'],'Hosing pushes hair and germs around.')]},
{n:6,name:'Breaking down',sum:'Big pieces, in the right order',learn:[
 ['Follow what is already there','Nearly every cut follows a seam, a bone or a joint. If you have to force it, stop and feel for the gap.','meat'],
 ['Shoulder','Lift the leg, slice underneath, and follow the ribs up and round the blade.','noshoulder'],
 ['Backstrap','One cut down the spine, one along the ribs. Keep the blade on bone both times.','noloin'],
 ['Hip joint','Work round the pelvis to the ball joint, open it, cut the ligament.','hind']],rounds:[
 line('shoulder'),line('loin'),line('neck'),line('neckbone'),line('flank'),
 order('Break down the carcass',['Lift out the tenderloins','Take off both shoulders','Lift off both backstraps','Take off the neck','Strip the flanks and ribs','Split off the haunches at the hip']),
 q('You feel hard resistance while taking off the haunch. What now?',['Stop and feel for the joint','Push harder','Saw straight through'],'The knife goes through the hip joint easily when it is in the right place.'),
 q('Where do you hold the knife to lift the backstrap cleanly?',['Against the bones','1 cm above the bones','In the middle of the muscle'],'Each centimetre you leave on the bone is backstrap you do not eat.'),
 q('Why take the shoulder off before the backstrap?',['It covers the front of the backstrap','It is heavier','It spoils faster'],'With the shoulder gone, you can see and reach the full length.'),
 q('Which tool should you not use on solid bone?',['A boning knife','A bone saw','A cleaver on a block'],'Bone chips the edge, and a twisted blade can snap.')]},
{n:7,name:'Finer cuts',sum:'Seams, steaks, roasts and dicing',learn:[
 ['Seam it out','Pull two muscles apart with your fingers until you see the thin white web between them. Touch the web with the knife tip and it opens.','haunch'],
 ['The inside','The topside is the big round muscle facing the other leg.','haunchin'],
 ['Silverskin','Lift a tab, pull it tight, tilt the edge up slightly and slide.','haunch'],
 ['Match the cut to the meal','Tender cuts for steaks. Whole haunch muscles for roasts. Shoulder, neck and shanks for curries and slow cooking. Clean trim for mince and sausages.','meat'],
 ['Size matters','Steaks 2.5 to 3 cm. Curry 3 to 4 cm. Stew 5 cm. Jerky 5 mm. Same size every time, so that it cooks evenly.']],rounds:[
 line('rump'),line('knuckle'),line('shank'),line('silver'),line('steak'),find('haunch',6,'rump'),find('haunchin',10,'topside'),
 q('Which is best for a long-cooked curry?',['Shoulder or neck','Backstrap','Tenderloin'],'Sinew inside those cuts melts and makes the sauce rich. Backstrap just dries out.'),
 q('Which is the best jerky cut?',['Topside','Neck','Ribs'],'It is a big, lean muscle with one grain direction.'),
 q('How thick should a venison steak be?',['2.5 to 3 cm','1 cm','6 cm'],'Thin steaks overcook before they brown.'),
 q('How big do you dice meat for curry?',['3 to 4 cm','1 cm','8 cm'],'It shrinks, and small pieces fall apart.'),
 q('Taking off silverskin, which way does the edge tilt?',['Slightly up, into the silver','Down, into the meat','Straight in'],'Up means you waste skin instead of meat.'),
 q('The sinew inside a shank: what do you do for slow cooking?',['Leave it in','Cut every bit out','Beat it flat'],'It turns to gelatine over a few hours.'),
 q('You want steaks and curry from one deer. What goes to curry first?',['Neck, shoulder and shanks','Backstrap and rump','Topside only'],'Keep tender cuts for steaks, and give curry the cuts it suits best.')]},
{n:8,name:'Finishing',sum:'Trimming, mince, packing, freezing',learn:[
 ['What goes in the mince','Clean red meat only. No glands, bruising, hair, thick sinew or dry edges.'],
 ['Keep it ice cold','Nearly freeze the meat and chill the mincer parts. Warm fat smears and spoils the texture.'],
 ['Lean meat needs fat','Venison has almost none. Add 10 to 20% beef or pork fat for burgers, and 25 to 30% pork back fat for sausages. Trim off deer fat, because it tastes waxy.'],
 ['Curing is weighing','Common dose: 2.5 g of cure no. 1 per kg of meat. Weigh it, and follow the packet. Never guess.'],
 ['Pack, label, freeze flat','No air, one meal per pack. Write the cut, use, weight and date. Freeze at -18°C.']],rounds:[
 q('Why does mince need to be cooked right through?',['Surface germs are mixed all the way through','It has more fat','It is older meat'],'Go to 75°C in the middle.'),
 q('Which goes in the waste tub?',['Glands, bruised and bloodshot meat','Small red pieces','Rib meat'],'Bloodshot meat spoils quickly and may hold bullet fragments.'),
 q('How much cure no. 1 is commonly used for 2 kg of meat?',['5 g','50 g','A handful'],'2.5 g per kg. Check the packet, because products differ.'),
 q('Your freezer pack is full of air. What happens?',['Freezer burn','Nothing','It thaws faster'],'Air dries the surface into grey, tough patches.'),
 q('How do you thaw a frozen roast?',['In the fridge, on a tray','On the bench','In hot water'],'Allow up to two days.'),
 q('Your mincer starts to smear and squash. What do you do?',['Stop, clear the sinew, and chill everything','Push harder','Add water'],'Sinew round the blade is the usual cause. Warm meat is next.'),
 q('Can you sell or swap your spare wild venison?',['No, not even as a swap','Yes, to friends','Yes, if it is frozen'],'You can share it with your household and hunting party. Trading it is illegal in New Zealand.'),
 q('Best use of rib meat and flank?',['Mince or sausages','Steaks','Biltong'],'Peel and trim it well, then mince.'),
 order('Make fresh sausages',['Chill the meat, fat and mincer','Mince the meat and fat','Mix in weighed salt and spices until sticky','Fry a small piece to taste','Fill the casings','Rest overnight in the fridge, then pack'])]},
{n:9,name:'Full carcass',sum:'The whole job, start to finish',learn:[
 ['Put it all together','You take one deer from field to freezer. Four things are scored: clean meat, meat saved, knife work and good decisions.','skin'],
 ['Mistakes carry on','If something goes wrong you have to deal with it properly before you move on.','opened']],full:true,rounds:[]}];
export const FULL=[
 q('You reach the deer. It ran well and looks healthy, and the area is clear of poison. What first?',['Put gloves on and set it steady on its back','Start skinning','Cut the throat glands out'],'Steady and clean before the first cut.'),
 line('belly'),q('You reach for the windpipe. Your knife hand is out of sight inside the chest. What matters most?',['Going slowly and knowing where both hands are','Going fast to get it done','Pulling the knife towards you'],'Most gutting cuts happen right here.'),
 find('organs',19,'stomach'),q('Glands are clean, the liver is smooth. You have an hour’s walk out. What now?',['Prop it open to cool while you get your gear ready','Wash it in the creek','Seal it in a plastic bag'],'Get the heat out straight away.'),
 q('Home. You have a spare fridge but no chiller. What do you do?',['Break it into big pieces and rack them at 0 to 4°C','Hang it in the shed for a week','Freeze it whole'],'Smaller pieces fit and cool faster.'),
 line('hide'),line('shoulder'),line('loin'),line('neck'),line('neckbone'),line('flank'),q('How do you free the haunch?',['Follow the pelvis to the ball joint and cut the ligament','Saw through the thigh bone','Pull until it breaks'],'Let the joint do the work.'),
 line('rump'),line('knuckle'),line('shank'),line('silver'),line('steak'),
 q('You planned steaks and curry. Where does the shoulder go?',['Curry','Steaks','The dog'],'It is made for long cooking.'),
 q('Last step. What goes on every pack?',['Cut, use, weight and date','Only the date','Nothing, you will remember'],'You will not remember in June.')];
// When a knife line goes badly, this happens, and you have to fix it.
export const TROUBLE={
 breast:['knife','The saw jammed and jumped, and nearly caught your other hand.',['Stop, move your hand well back, and restart with light strokes','Push harder to free it','Swap to your knife and chop'],'Light strokes and a clear hand. The saw should never need force.'],
 hide:['clean','You cut through the hide, and now there is hair on the meat.',['Pick the hairs off, trim the spot with a clean knife, and carry on from the inside','Hose it all down','Leave it, as cooking sorts it out'],'Water spreads hair and germs. Pick, trim and keep the edge turned to the hide.'],
 neckbone:['clean','The saw slid off the spine and into the meat, and there is bone dust all over it.',['Wipe off the dust, trim the torn meat, and restart in a groove','Rinse the carcass','Leave it and keep sawing'],'Bone dust turns gritty and spoils meat sooner. Start with light backward strokes.'],
 silver:['waste','You dug in, and a strip of good meat came off with the silver.',['Tilt the edge up, start a new tab, and put the strip in the mince tub','Carry on at the same angle','Leave the rest of the silver on'],'A small change of angle makes all the difference.'],
 steak:['waste','That steak is thick on one side and thin on the other.',['Square up the end, keep the odd piece for curry, and cut the next one in a single stroke','Serve it anyway','Hammer it flat'],'Uneven steaks overcook at the thin end.'],
 belly:['clean','You went too deep and nicked the stomach. Green liquid is leaking out.',['Pinch or block the hole, finish gutting, then cut away soiled meat','Tip water in to flush it','Ignore it and carry on'],'Contain it first. Then trim wide with a clean knife.'],
 shoulder:['waste','You cut into the shoulder muscle and left a slab on the ribs.',['Stop, trim the slab off clean and put it in the mince tub','Leave it for the dog','Keep cutting the same way'],'Nothing clean is wasted if you catch it early.'],
 loin:['waste','You drifted off the bone and sliced into the backstrap.',['Put the blade back on the bone and start again from there','Finish the cut through the muscle','Pull hard to tear it off'],'The damaged end becomes medallions or curry.'],
 neck:['knife','You hit bone and twisted the blade. There is a chip in the edge.',['Stop, find the chip, swap knives and fix the edge later','Keep going harder','Wipe it and carry on'],'A steel chip in the meat can break a tooth, so find it or throw that piece out.'],
 flank:['waste','You left a lot of flank meat behind.',['Go back along the last rib and take it off clean','Leave it','Hack it off quickly'],'Flank makes good mince.'],
 knuckle:['waste','You missed the seam and cut across two muscles.',['Find the white web with your fingers and follow that','Finish the straight cut','Cut deeper to reach the bone'],'A cross-cut piece goes to curry or mince instead of a roast.'],
 rump:['waste','You cut above the hip bone and left rump behind.',['Go back and follow the bone with the knife tip','Leave it on the bone','Saw the hip off'],'The rump is some of the best steak on the deer.'],
 shank:['knife','You are cutting into solid bone and the knife is skidding.',['Stop, bend the leg and feel for the joint','Hit the knife with a hammer','Lean on it with your body weight'],'Skidding on bone is how people get stabbed.']};
// Knife lines, in fractions of the picture (0..1). Filled in to match img/*.webp
export const LINES={
 breast:{img:'gutted',name:'Saw through the breastbone',tip:'Along the middle of the chest, from the belly end to the neck.',pts:[[.335,.5],[.21,.5]]},
 hide:{img:'skinning',name:'Free the hide where it sticks',tip:'Down the edge where hide meets meat, from the back to the belly.',pts:[[.468,.37],[.47,.52],[.468,.65]]},
 neckbone:{img:'noloin',after:'noneck',name:'Saw through the neck bone',tip:'Straight across the spine, in the cut you already made.',pts:[[.725,.2],[.765,.3],[.795,.38]]},
 silver:{img:'loin1',after:'loin2',name:'Take off the silverskin',tip:'Along the shiny strip, from end to end.',pts:[[.17,.43],[.4,.42],[.62,.42],[.83,.43]]},
 steak:{img:'loin2',after:'loin3',name:'Cut a steak',tip:'Straight across the grain, in one pull.',pts:[[.637,.34],[.64,.46],[.643,.57]]},
 belly:{img:'belly',name:'Open the belly',tip:'From just behind the breastbone, straight back to the pelvis.',pts:[[.38,.5],[.85,.5]]},
 shoulder:{img:'meat',after:'noshoulder',name:'Take off the shoulder',tip:'Up the back edge of the shoulder, over the top of the blade.',pts:[[0.652,0.672],[0.614,0.54],[0.58,0.399],[0.591,0.308],[0.644,0.247],[0.705,0.227]]},
 loin:{img:'noshoulder',after:'noloin',name:'Free the bottom edge of the backstrap',tip:'Along the top of the ribs, from the neck to the hip.',pts:[[0.674,0.285],[0.538,0.286],[0.402,0.288],[0.25,0.283]]},
 neck:{img:'noloin',name:'Cut round the neck to the bone',tip:'Straight down in front of the first rib.',pts:[[0.735,0.227],[0.788,0.359],[0.826,0.5],[0.833,0.621]]},
 flank:{img:'noneck',name:'Take off the flank at the last rib',tip:'Follow the last rib, from the spine to the belly.',pts:[[0.432,0.293],[0.409,0.399],[0.386,0.52],[0.36,0.641]]},
 knuckle:{img:'haunch',name:'Open the seam between knuckle and silverside',tip:'Down the groove in the middle of the haunch.',pts:[[0.48,0.323],[0.497,0.385],[0.512,0.448],[0.525,0.51],[0.542,0.573],[0.56,0.635],[0.58,0.698]]},
 rump:{img:'haunch',name:'Separate the rump',tip:'Under the rump, above the silverside and knuckle.',pts:[[.4,.2],[.45,.262],[.5,.225],[.56,.178],[.62,.19]]},
 shank:{img:'haunch',name:'Take off the hind shank',tip:'Across the leg at the knee joint.',pts:[[.39,.79],[.45,.75],[.52,.77],[.59,.76]]}};
