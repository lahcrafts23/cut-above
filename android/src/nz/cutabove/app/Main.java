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

/** Shows the web app from files inside the APK. It has no internet permission and needs none. */
public class Main extends Activity {
  static final String HOST = "appassets.androidplatform.net", START = "https://" + HOST + "/index.html";
  static final int OPEN = 1, SAVE = 2;
  WebView web;
  ValueCallback<Uri[]> picking;
  String saving;

  @Override public void onCreate(Bundle state) {
    super.onCreate(state);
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
      try { return new WebResourceResponse(t, enc, 200, "OK", h, getAssets().open("www/" + p)); } catch (IOException e) { }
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

  /** Called from js/app.js. */
  class Bridge {
    @JavascriptInterface public void sideways(final boolean on) {
      runOnUiThread(new Runnable() { public void run() {
        setRequestedOrientation(on ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE : ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED);
        web.setSystemUiVisibility(on ? View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY : 0);
      }});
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
