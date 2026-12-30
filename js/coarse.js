// A lighter copy of a shape for when it is far away: points close together become one. Uses the same points, so it costs almost no memory.
// Each group is thinned on its own, so an apron never borrows points from the shirt under it.
export function coarse(P,ix,cell,groups=[{start:0,count:ix.length}]){const out=[],gs=[];for(const g of groups){const c=g.cell||cell,M=new Map,rep=new Map,R=v=>Math.round(v/c)+512,to=i=>{let r=rep.get(i);if(r==null){const k=(R(P[i*3])*1024+R(P[i*3+1]))*1024+R(P[i*3+2]);r=M.get(k);if(r==null)M.set(k,r=i);rep.set(i,r)}return r};
 const s=out.length;for(let i=g.start;i<g.start+g.count;i+=3){const a=to(ix[i]),b=to(ix[i+1]),d=to(ix[i+2]);if(a!==b&&b!==d&&a!==d)out.push(a,b,d)}gs.push([s,out.length-s])}return{ix:Uint32Array.from(out),groups:gs}}
