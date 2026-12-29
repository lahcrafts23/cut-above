# Cut Above

Learn to butcher an animal properly, from field to freezer. An offline web app with guides, a use planner and a training game. Stage 1 covers deer.

Plain HTML, CSS and JavaScript. There is no install step: serve the folder and open it.

- `data/` guide text, gear, levels. `data/deer.js` is the deer pack.
- `js/plan.js` decides which cut goes to which use.
- `tools/deer.c` is the deer model. It renders every picture and 3D mesh, so they always match.
- `tools/pack.py` turns renders into WebP. `tools/build.py` rebuilds `sw.js`, `pack-deer.json`, tap maps and icons. **Run `python3 tools/build.py` after every change**, or phones keep the old version.

Safety advice follows New Zealand sources listed in `data/deer.js`. three.js is MIT; Rokkitt and Karla are under the SIL Open Font License.
