package pl.rc20.panel;
import android.app.Activity;
import android.content.Intent;
import android.net.*;
import android.os.Bundle;
import android.webkit.*;
import android.view.*;
import android.widget.*;
import org.json.JSONObject;
import java.io.*;
import java.net.*;
import java.util.concurrent.*;
import java.nio.charset.StandardCharsets;

public class MainActivity extends Activity {
    private WebView web;
    private String pendingFile;
    private final ExecutorService io = Executors.newSingleThreadExecutor();
    private static String read(InputStream input,int limit) throws IOException {
        try(InputStream in=input; ByteArrayOutputStream data=new ByteArrayOutputStream()){
            if(in==null)throw new IOException("Brak danych");
            byte[] buf=new byte[4096]; int n;
            while((n=in.read(buf))!=-1){
                if(data.size()+n>limit)throw new IOException("Za duży plik");
                data.write(buf,0,n);
            }
            return data.toString("UTF-8");
        }
    }
    private void script(String js){
        runOnUiThread(()->{if(!isFinishing()&&!isDestroyed())web.evaluateJavascript(js,null);});
    }
    @Override public void onCreate(Bundle b){
        super.onCreate(b);
        FrameLayout root=new FrameLayout(this);
        root.setBackgroundColor(0xff101215);
        root.setOnApplyWindowInsetsListener((v,i)->{
            v.setPadding(i.getSystemWindowInsetLeft(),i.getSystemWindowInsetTop(),i.getSystemWindowInsetRight(),i.getSystemWindowInsetBottom());
            return i;
        });
        web=new WebView(this);web.setBackgroundColor(0xff101215);
        root.addView(web);setContentView(root);
        WebSettings settings=web.getSettings();
        settings.setDomStorageEnabled(true);settings.setJavaScriptEnabled(true);settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);settings.setBlockNetworkLoads(true);
        web.setWebViewClient(new WebViewClient(){
            @Override public boolean shouldOverrideUrlLoading(WebView w,WebResourceRequest r){return true;}
        });
        web.setWebChromeClient(new WebChromeClient());
        web.addJavascriptInterface(new Link(),"Receiver");
        try{
            web.loadDataWithBaseURL("https://rc20.invalid/",read(getAssets().open("index.html"),250000),"text/html","UTF-8",null);
        }catch(IOException e){Toast.makeText(this,"Brak panelu",Toast.LENGTH_LONG).show();}
    }
    private String request(String cmd,String payload)throws Exception{
        String path;
        boolean post=false;
        switch(cmd){
            case "light":path="light";post=true;break;
            case "state":path="state";break;
            case "read":path="config";break;
            case "apply":path="config";post=true;break;
            case "save":path="save";post=true;break;
            default:throw new IOException("Nieznane polecenie");
        }
        ConnectivityManager manager=(ConnectivityManager)getSystemService(CONNECTIVITY_SERVICE);
        Network wifi=null;
        for(Network net:manager.getAllNetworks()){
            NetworkCapabilities caps=manager.getNetworkCapabilities(net);
            if(caps!=null&&caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)&&!caps.hasTransport(NetworkCapabilities.TRANSPORT_VPN)){
                wifi=net;break;
            }
        }
        if(wifi==null)throw new IOException("Połącz telefon z Wi-Fi RC20-CONFIG.");
        HttpURLConnection conn=(HttpURLConnection)wifi.openConnection(new URL("http://192.168.4.1/api/"+path));
        try{
            conn.setInstanceFollowRedirects(false);conn.setConnectTimeout(2500);conn.setReadTimeout(6000);conn.setUseCaches(false);
            if(post){
                byte[] bytes=payload.getBytes(StandardCharsets.UTF_8);
                if(bytes.length>48000)throw new IOException("Konfiguracja przekracza 48 kB");
                conn.setRequestMethod("POST");conn.setDoOutput(true);conn.setFixedLengthStreamingMode(bytes.length);
                conn.setRequestProperty("Content-Type","application/json");
                try(OutputStream out=conn.getOutputStream()){out.write(bytes);}
            }
            int code=conn.getResponseCode();
            if(code<200||code>299)throw new IOException("HTTP "+code+" — sprawdź stan i ustawienia RC20");
            return read(conn.getInputStream(),65536);
        }finally{conn.disconnect();}
    }
    public class Link {
        @JavascriptInterface public String layout(){return getPreferences(MODE_PRIVATE).getString("order","[]");}
        @JavascriptInterface public void storeLayout(String data){if(data.length()<80)getPreferences(MODE_PRIVATE).edit().putString("order",data).apply();}
        @JavascriptInterface public void call(int id,String cmd,String payload){
            io.execute(()->{
                try{
                    String result=request(cmd,payload);
                    script("reply("+id+",true,"+JSONObject.quote(result)+")");
                }catch(Exception e){
                    String err=e.getMessage();
                    script("reply("+id+",false,"+JSONObject.quote(err==null?"Brak połączenia":err)+")");
                }
            });
        }
        @JavascriptInterface public void files(String data){
            runOnUiThread(()->{
                boolean save=!data.isEmpty();pendingFile=save?data:null;
                Intent i=new Intent(save?Intent.ACTION_CREATE_DOCUMENT:Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);i.setType(save?"application/json":"*/*");
                if(save)i.putExtra(Intent.EXTRA_TITLE,"rx20-profiles.json");
                try{startActivityForResult(i,save?12:11);}catch(Exception e){script("note('Brak systemowego menedżera plików')");}
            });
        }
    }
    @Override protected void onActivityResult(int requestCode,int resultCode,Intent data){
        super.onActivityResult(requestCode,resultCode,data);
        if(resultCode!=RESULT_OK||data==null||data.getData()==null)return;
        Uri uri=data.getData();String payload=pendingFile;pendingFile=null;
        io.execute(()->{
            try{
                if(requestCode==11)script("importFile("+JSONObject.quote(read(getContentResolver().openInputStream(uri),160000))+")");
                if(requestCode==12&&payload!=null){
                    try(OutputStream out=getContentResolver().openOutputStream(uri,"wt")){out.write(payload.getBytes(StandardCharsets.UTF_8));}
                    script("note('Wyeksportowano plik JSON')");
                }
            }catch(Exception e){script("note('Błąd odczytu lub zapisu pliku')");}
        });
    }
    @Override public void onBackPressed(){web.evaluateJavascript("backPanel()",v->{if(!"true".equals(v))moveTaskToBack(true);});}
    @Override protected void onPause(){web.onPause();super.onPause();}
    @Override protected void onResume(){super.onResume();web.onResume();}
    @Override protected void onDestroy(){io.shutdownNow();web.destroy();super.onDestroy();}
}
