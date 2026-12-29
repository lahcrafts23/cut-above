package nz.cutabove.app;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Set;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * Updates the web files without reinstalling the app. update.json lists every file with its SHA-256.
 * Changed files are stored by hash, checked, and only then does current.json switch over to them.
 * If an updated version fails to start twice, the app goes back to the files inside the APK.
 */
class Updater {
  interface Bundled { InputStream open(String path) throws IOException; }
  interface Progress { void at(int percent); }
  static final int MAX = 30 << 20;

  final File dir, blobs, current, tries;
  final Bundled bundled;
  final String[] bases;
  final JSONObject base;
  volatile JSONObject now;

  Updater(File dir, Bundled bundled, String[] bases) throws IOException, JSONException {
    this.dir = dir; this.bundled = bundled; this.bases = bases;
    blobs = new File(dir, "blobs"); current = new File(dir, "current.json"); tries = new File(dir, "tries");
    blobs.mkdirs();
    base = new JSONObject(new String(read(bundled.open("update.json"), MAX), "UTF-8"));
    now = base;
    try {
      if (current.exists()) {
        JSONObject c = new JSONObject(new String(read(new FileInputStream(current), MAX), "UTF-8"));
        long failed = tries.length();
        if (c.getInt("build") > base.getInt("build") && failed < 2 && complete(c)) {
          FileOutputStream o = new FileOutputStream(tries, true);
          try { o.write('x'); } finally { o.close(); }
          now = c;
        } else { current.delete(); tries.delete(); }
      }
    } catch (Exception e) { current.delete(); tries.delete(); now = base; }
  }

  /** The page calls this once it has drawn, which proves the version works. */
  void started() { tries.delete(); }

  InputStream open(String path) throws IOException {
    String sha = now.optJSONObject("files").optString(path, "");
    if (now == base || sha.equals(base.optJSONObject("files").optString(path, "-"))) return bundled.open(path);
    if (sha.length() != 64) throw new IOException("not listed");
    return new FileInputStream(new File(blobs, sha));
  }

  JSONObject latest() throws IOException, JSONException {
    IOException last = null;
    JSONObject best = null;
    for (String b : bases) {
      try {
        JSONObject j = new JSONObject(new String(get(b + "update.json?t=" + System.currentTimeMillis()), "UTF-8"));
        check(j);
        j.put("from", b);
        if (best == null || j.getInt("build") > best.getInt("build")) best = j;
      } catch (IOException e) { last = e; } catch (JSONException e) { last = new IOException("bad list"); }
    }
    if (best == null) throw last == null ? new IOException("no source") : last;
    return best;
  }

  static void check(JSONObject j) throws IOException, JSONException {
    j.getInt("build"); j.getInt("shell"); j.getString("version");
    JSONObject f = j.getJSONObject("files");
    if (!f.has("index.html") || !f.has("js/app.js")) throw new IOException("incomplete list");
    for (Iterator<String> i = f.keys(); i.hasNext();) {
      String p = i.next();
      if (!p.matches("[A-Za-z0-9_][A-Za-z0-9_./-]*") || p.contains("..") || !f.getString(p).matches("[0-9a-f]{64}")) throw new IOException("bad entry");
    }
  }

  boolean have(JSONObject f, String p) throws JSONException {
    String sha = f.getString(p);
    return sha.equals(base.getJSONObject("files").optString(p)) || new File(blobs, sha).exists();
  }

  boolean complete(JSONObject j) throws JSONException {
    JSONObject f = j.getJSONObject("files");
    for (Iterator<String> i = f.keys(); i.hasNext();) if (!have(f, i.next())) return false;
    return true;
  }

  synchronized void install(JSONObject j, Progress say) throws Exception {
    JSONObject f = j.getJSONObject("files");
    int n = 0, total = f.length();
    for (Iterator<String> i = f.keys(); i.hasNext();) {
      String p = i.next(), sha = f.getString(p);
      if (!have(f, p)) {
        byte[] d = get(j.getString("from") + p + "?v=" + sha.substring(0, 12));
        if (!sha.equals(sha256(d))) throw new IOException("changed while downloading: " + p);
        write(new File(blobs, sha), d);
      }
      say.at(++n * 100 / total);
    }
    write(current, j.toString().getBytes("UTF-8"));
    tries.delete();
    now = j;
    Set<String> keep = new HashSet<String>();
    for (Iterator<String> i = f.keys(); i.hasNext();) keep.add(f.getString(i.next()));
    File[] old = blobs.listFiles();
    if (old != null) for (File x : old) if (!keep.contains(x.getName())) x.delete();
  }

  static void write(File to, byte[] d) throws IOException {
    File t = new File(to.getPath() + ".part");
    FileOutputStream o = new FileOutputStream(t);
    try { o.write(d); o.getFD().sync(); } finally { o.close(); }
    if (!t.renameTo(to)) throw new IOException("could not save");
  }

  static byte[] get(String url) throws IOException {
    HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
    c.setConnectTimeout(12000); c.setReadTimeout(20000); c.setUseCaches(false);
    try {
      if (c.getResponseCode() != 200) throw new IOException("HTTP " + c.getResponseCode());
      return read(c.getInputStream(), MAX);
    } finally { c.disconnect(); }
  }

  static byte[] read(InputStream in, int max) throws IOException {
    try {
      ByteArrayOutputStream o = new ByteArrayOutputStream();
      byte[] b = new byte[16384];
      for (int n; (n = in.read(b)) > 0;) { o.write(b, 0, n); if (o.size() > max) throw new IOException("too big"); }
      return o.toByteArray();
    } finally { in.close(); }
  }

  static String sha256(byte[] d) throws Exception {
    StringBuilder s = new StringBuilder();
    for (byte x : MessageDigest.getInstance("SHA-256").digest(d)) s.append(String.format("%02x", x & 255));
    return s.toString();
  }
}
