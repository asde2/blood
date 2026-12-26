package blood.game;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.graphics.Color;
import android.net.Uri;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Vibrator;
import android.view.View;
import android.view.WindowManager;
import android.view.inputmethod.InputMethodManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.io.ByteArrayInputStream;
import java.io.IOException;

/** A game made with Blood: the page of the game on the whole screen. */
public class Main extends Activity {
    static final String HOME = "https://game.blood.local/";
    private WebView web;
    private Net net;
    private WifiManager.MulticastLock hearing;

    public class Phone {
        @JavascriptInterface public int host(int port) { hear(true); return net.host(port); }
        @JavascriptInterface public int join(String address, int port) { return net.join(address, port); }
        @JavascriptInterface public void look(int port) { net.look(port); }
        @JavascriptInterface public void title(String text) { net.title(text); }
        @JavascriptInterface public String poll() { return net.poll(); }
        @JavascriptInterface public int send(int to, String data) { return net.send(to, data); }
        @JavascriptInterface public void kick(int to) { net.kick(to); }
        @JavascriptInterface public void close() { hear(false); net.close(); }
        @JavascriptInterface public String address() { return net.address(); }
        @JavascriptInterface public void leave() { runOnUiThread(new Runnable() { public void run() { finish(); } }); }
        @JavascriptInterface public void link(String to) {
            if (to.startsWith("https://") || to.startsWith("http://")) try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(to))); } catch (RuntimeException e) { }
        }
        @JavascriptInterface public void keyboard() {
            runOnUiThread(new Runnable() { public void run() {
                web.requestFocus();
                ((InputMethodManager) getSystemService(INPUT_METHOD_SERVICE)).showSoftInput(web, 0);
            } });
        }
        @JavascriptInterface public void buzz(int ms) {
            Vibrator v = (Vibrator) getSystemService(VIBRATOR_SERVICE);
            if (v == null) return;
            if (ms <= 0) v.cancel(); else v.vibrate(Math.min(ms, 5000));
        }
    }

    // Without this Android keeps the questions "who plays here?" from games.
    private synchronized void hear(boolean on) {
        try {
            if (on && hearing == null) {
                hearing = ((WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE)).createMulticastLock("blood");
                hearing.acquire();
            } else if (!on && hearing != null) {
                hearing.release();
                hearing = null;
            }
        } catch (RuntimeException e) { hearing = null; }
    }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        try { getAssets().open("portrait").close(); setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT); } catch (IOException e) { }
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) try {
            WindowManager.LayoutParams p = getWindow().getAttributes();
            WindowManager.LayoutParams.class.getField("layoutInDisplayCutoutMode").setInt(p, 1);
            getWindow().setAttributes(p);
        } catch (Exception e) { }
        net = new Net();
        web = new WebView(this);
        web.setBackgroundColor(Color.BLACK);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setAllowFileAccess(false);
        s.setAllowContentAccess(false);
        s.setTextZoom(100);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        web.setWebViewClient(new WebViewClient() {
            @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) {
                String to = r.getUrl().toString();
                if (!to.startsWith(HOME)) return null;
                String name = to.substring(HOME.length());
                if (name.isEmpty()) name = "index.html";
                String kind = name.endsWith(".html") ? "text/html" : name.endsWith(".css") ? "text/css" : "text/javascript";
                try { return new WebResourceResponse(kind, "utf-8", getAssets().open(name)); }
                catch (IOException e) { return new WebResourceResponse("text/plain", "utf-8", 404, "None", null, new ByteArrayInputStream(new byte[0])); }
            }
            @Override public boolean shouldOverrideUrlLoading(WebView v, String to) {
                if (to.startsWith(HOME)) return false;
                new Phone().link(to);
                return true;
            }
        });
        web.addJavascriptInterface(new Phone(), "BloodPhone");
        setContentView(web);
        wide();
        web.loadUrl(HOME);
    }

    private void wide() {
        web.setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }

    @Override public void onWindowFocusChanged(boolean on) { super.onWindowFocusChanged(on); if (on) wide(); }
    @Override protected void onPause() { super.onPause(); web.onPause(); }
    @Override protected void onResume() { super.onResume(); web.onResume(); }
    @Override public void onBackPressed() { web.evaluateJavascript("phone_back()", null); }
    @Override protected void onDestroy() {
        hear(false);
        net.close();
        web.destroy();
        super.onDestroy();
    }
}
