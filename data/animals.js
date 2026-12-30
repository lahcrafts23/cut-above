// Search catalogue. ready = a hand-built pack exists. near = closest match to offer until then.
const g=(group,near,list)=>list.map(([name,also=''])=>({name,also,group,near}));
export const CATALOGUE=[
 ...[['Red deer','stag hind venison',100],['Fallow deer','buck doe venison',50],['Sika deer','stag hind venison',60],['Sambar deer','stag hind venison',180],['Rusa deer','stag hind venison',85],['White-tailed deer','whitetail buck doe',55],['Wapiti','elk bull cow',250]].map(([name,also,kg])=>({name,also:also+' deer',kg,group:'Deer',ready:'deer'})),
 ...[['Sheep','lamb hogget mutton ewe ram','sheep',55],['Goat','kid chevon','goat',40],['Pig','pork hog bacon ham sow','pig',90],['Cattle','beef cow steer bull veal heifer beast','cattle',500]].map(([name,also,ready,kg])=>({name,also,ready,kg,group:'Farmed'})),
 ...[['Wild pig','boar sow','pig',55],['Wild goat','billy nanny feral','goat',35],['Wild sheep','feral arapawa merino','sheep',40]].map(([name,also,ready,kg])=>({name,also,ready,kg,group:'Big game'})),
 ...[['Tahr','himalayan bull nanny','tahr',70],['Chamois','buck doe','chamois',30]].map(([name,also,ready,kg])=>({name,also,ready,kg,group:'Big game'})),
 ...g('Small game','deer',[['Rabbit'],['Hare'],['Possum','brushtail'],['Wallaby','bennetts dama']]),
 ...g('Poultry',null,[['Chicken','hen rooster chook'],['Duck'],['Turkey'],['Goose','geese']]),
 ...g('Game birds',null,[['Mallard','wild duck'],['Paradise duck','paradise shelduck putangitangi'],['Shoveler','kuruwhengi'],['Canada goose','geese'],['Black swan'],['Pūkeko','pukeko'],['Pheasant'],['Quail','california'],['Wild turkey']]),
 ...g('Fish',null,[['Snapper','tamure round fish'],['Trout','brown rainbow round fish'],['Kahawai','round fish'],['Flounder','patiki flatfish']]),
 ...g('Just for fun','sheep',[['Alpaca']]),...g('Just for fun','deer',[['Kangaroo']]),...g('Just for fun',null,[['Emu'],['Ostrich'],['Crocodile'],['Eel','tuna'],['Crayfish','koura lobster'],['Octopus']])];
const plain=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'');
export function search(q){q=plain(q.trim());if(!q)return CATALOGUE;const hit=a=>{const w=plain(a.name+' '+a.also).split(/[\s-]+/),n=plain(a.name);return n===q?4:n.startsWith(q)?3:w.some(x=>x.startsWith(q))?2:n.includes(q)?1:0};return CATALOGUE.map(a=>[hit(a),a]).filter(x=>x[0]).sort((a,b)=>b[0]-a[0]).map(x=>x[1])}
