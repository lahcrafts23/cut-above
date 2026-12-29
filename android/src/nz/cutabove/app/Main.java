package nz.cutabove.app;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.net.Uri;
import android.os.Bundle;
import android.view.View;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.util.HashMap;
import java.util.Map;
import org.json.JSONObject;

/** Shows the web app from files on the phone. The internet is used only by Updater; the page itself never reaches it. */
public class Main extends Activity {
  static final String HOST = "appassets.androidplatform.net", START = "https://" + HOST + "/index.html";
  static final int OPEN = 1, SAVE = 2;
  WebView web;
  ValueCallback<Uri[]> picking;
  String saving;
  Updater up;
  JSONObject found;
  static final int SHELL = 3; // same as versionCode; raise it when this Java code changes
  static final String[] BASES = {"https://lahcrafts23.github.io/cut-above/", "https://raw.githubusercontent.com/lahcrafts23/cut-above/main/"};

  @Override public void onCreate(Bundle state) {
    super.onCreate(state);
    turn(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT, false);
    try {
      up = new Updater(getFilesDir(), new Updater.Bundled() {
        public java.io.InputStream open(String p) throws IOException { return getAssets().open("www/" + p); }
      }, BASES);
    } catch (Exception e) { throw new IllegalStateException(e); }
    web = new WebView(this);
    web.setBackgroundColor(0xff4a1015);
    setContentView(web);
    WebSettings s = web.getSettings();
    s.setJavaScriptEnabled(true);
    s.setDomStorageEnabled(true);
    s.setAllowFileAccess(false);
    s.setAllowContentAccess(false);
    s.setTextZoom(100);
    web.addJavascriptInterface(new Bridge(), "CutAboveApp");
    web.setWebViewClient(new WebViewClient() {
      @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) { return serve(r.getUrl()); }
      @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) {
        Uri u = r.getUrl();
        if (HOST.equals(u.getHost())) return false;
        browse(u);
        return true;
      }
    });
    web.setWebChromeClient(new WebChromeClient() {
      @Override public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> cb, FileChooserParams p) {
        if (picking != null) picking.onReceiveValue(null);
        picking = cb;
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        try { startActivityForResult(i, OPEN); } catch (Exception e) { picking = null; cb.onReceiveValue(null); }
        return true;
      }
    });
    if (state == null || web.restoreState(state) == null) web.loadUrl(START);
  }

  static String type(String p) {
    String e = p.substring(p.lastIndexOf('.') + 1);
    if (e.equals("html")) return "text/html";
    if (e.equals("js")) return "text/javascript";
    if (e.equals("css")) return "text/css";
    if (e.equals("json")) return "application/json";
    if (e.equals("webp")) return "image/webp";
    if (e.equals("png")) return "image/png";
    if (e.equals("woff2")) return "font/woff2";
    return "application/octet-stream";
  }

  WebResourceResponse serve(Uri u) {
    Map<String, String> h = new HashMap<String, String>();
    h.put("Cache-Control", "no-store");
    String p = u.getPath();
    if (HOST.equals(u.getHost()) && p != null) {
      p = p.equals("/") ? "index.html" : p.substring(1);
      String t = type(p), enc = t.startsWith("text/") || t.endsWith("json") ? "utf-8" : null;
      try { return new WebResourceResponse(t, enc, 200, "OK", h, up.open(p)); } catch (IOException e) { }
    }
    return new WebResourceResponse("text/plain", "utf-8", 404, "Not Found", h, new ByteArrayInputStream(new byte[0]));
  }

  void browse(Uri u) {
    if (!"https".equals(u.getScheme()) && !"tel".equals(u.getScheme())) return;
    try { startActivity(new Intent("tel".equals(u.getScheme()) ? Intent.ACTION_DIAL : Intent.ACTION_VIEW, u)); } catch (Exception e) { }
  }

  @Override protected void onActivityResult(int code, int result, Intent data) {
    Uri u = result == RESULT_OK && data != null ? data.getData() : null;
    if (code == OPEN && picking != null) {
      picking.onReceiveValue(u == null ? null : new Uri[] {u});
      picking = null;
    } else if (code == SAVE) {
      boolean ok = false;
      if (u != null && saving != null) {
        try { OutputStream o = getContentResolver().openOutputStream(u, "wt"); try { o.write(saving.getBytes("UTF-8")); ok = true; } finally { o.close(); } } catch (Exception e) { }
      }
      saving = null;
      if (u != null) web.evaluateJavascript("dispatchEvent(new CustomEvent('saved',{detail:" + ok + "}))", null);
    }
  }

  @Override public void onBackPressed() { if (web.canGoBack()) web.goBack(); else super.onBackPressed(); }
  @Override protected void onSaveInstanceState(Bundle b) { super.onSaveInstanceState(b); web.saveState(b); }
  @Override protected void onPause() { super.onPause(); web.onPause(); }
  @Override protected void onResume() { super.onResume(); web.onResume(); }
  @Override protected void onDestroy() { web.destroy(); super.onDestroy(); }

  void tell(final String state, final JSONObject j, final int percent) {
    final JSONObject d = new JSONObject();
    try {
      d.put("state", state); d.put("percent", percent);
      if (j != null) { d.put("version", j.optString("version")); d.put("notes", j.optString("notes")); }
    } catch (Exception e) { }
    runOnUiThread(new Runnable() { public void run() { if (!isDestroyed()) web.evaluateJavascript("dispatchEvent(new CustomEvent('update',{detail:" + d + "}))", null); } });
  }

  /** Leaving the game asks for portrait outright. Just letting go would leave a phone lying flat stuck sideways. */
  void turn(int way, boolean full) {
    setRequestedOrientation(way);
    if (web != null) web.setSystemUiVisibility(full ? View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY : 0);
  }

  /** Called from js/app.js. */
  class Bridge {
    @JavascriptInterface public void started() { up.started(); }
    @JavascriptInterface public String version() { return up.now.optString("version"); }
    @JavascriptInterface public void check() {
      new Thread() { public void run() {
        try {
          JSONObject j = up.latest();
          found = j;
          tell(j.getInt("build") <= up.now.getInt("build") ? "none" : j.getInt("shell") > SHELL ? "shell" : "ready", j, 0);
        } catch (Exception e) { tell("offline", null, 0); }
      }}.start();
    }
    @JavascriptInterface public void update() {
      final JSONObject j = found;
      if (j == null) return;
      new Thread() { public void run() {
        try {
          up.install(j, new Updater.Progress() { int last = -1; public void at(int p) { if (p != last) { last = p; tell("busy", j, p); } } });
          runOnUiThread(new Runnable() { public void run() { web.clearCache(true); web.reload(); } });
        } catch (Exception e) { tell("failed", j, 0); }
      }}.start();
    }
    @JavascriptInterface public void sideways(final boolean on) {
      runOnUiThread(new Runnable() { public void run() { turn(on ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE : ActivityInfo.SCREEN_ORIENTATION_PORTRAIT, on); }});
    }
    /** Follow the phone and its rotation lock. */
    @JavascriptInterface public void free() {
      runOnUiThread(new Runnable() { public void run() { turn(ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED, false); }});
    }
    @JavascriptInterface public void awake(final boolean on) {
      runOnUiThread(new Runnable() { public void run() {
        if (on) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
      }});
    }
    @JavascriptInterface public void save(final String name, final String text) {
      runOnUiThread(new Runnable() { public void run() {
        saving = text;
        Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("application/json");
        i.putExtra(Intent.EXTRA_TITLE, name);
        try { startActivityForResult(i, SAVE); } catch (Exception e) { saving = null; }
      }});
    }
  }
}
