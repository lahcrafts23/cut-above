# Cut Above

Learn to butcher an animal properly, from field to freezer. An offline web app with guides, a use planner and a training game. Stage 1 covers deer.

Plain HTML, CSS and JavaScript. There is no install step: serve the folder and open it.

- `data/` guide text, gear, levels. `data/deer.js` is the deer pack.
- `js/plan.js` decides which cut goes to which use.
- `tools/deer.c` is the deer model. It renders every picture and 3D mesh, so they always match.
- `tools/pack.py` turns renders into WebP. `tools/build.py` rebuilds `sw.js`, `pack-deer.json`, tap maps and icons. **Run `python3 tools/build.py` after every change**, or phones keep the old version.

Safety advice follows New Zealand sources listed in `data/deer.js`. three.js is MIT; Rokkitt and Karla are under the SIL Open Font License.

## Android app and updates

`android/build.sh` builds the APK. The app checks `update.json` on GitHub Pages (then raw GitHub) and downloads only changed files.

To release: edit `version` and `notes` in `version.json`, run `python3 tools/build.py`, commit and push to `main`. Phones then show an update button.
Raise `shell` in `version.json`, `SHELL` in `Main.java` and the APK version code together, and only when code in `android/` changes. That needs a new APK signed with the same key.

Gear pictures are in `img/gear`. `data/photos.js` lists the real photos and their photographers (CC BY 2.0); the rest are computer-made.

`data/cuts.js` holds the tool choice and step-by-step detail for every cut in the game. `img/tools` holds the knife cut-outs.

`data/harm.js` holds the real-life consequences of each bad cut, and `js/harm.js` paints the damage and handles trimming it away.
