package fr.setivos.animone3d;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;

import org.libsdl.app.SDLActivity;

/** Activité du jeu : celle de SDL, plus un téléchargement HTTP appelé depuis le code C (plat.h, httpRequete),
    et la mise à jour du jeu (source/maj.h) : télécharger la nouvelle APK depuis le NAS puis ouvrir l'installeur d'Android. */
public class Animone3DActivity extends SDLActivity {
    /** « Quitter » de l'écran titre : le processus se ferme aussi, sinon le jeu rouvert retrouverait les variables de la partie d'avant. */
    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing()) System.exit(0);
    }

    /** GET : renvoie la réponse si le serveur répond 2xx, sinon null. */
    public static byte[] httpGet(String adresse, int delaiSecondes) {
        HttpURLConnection c = null;
        try {
            c = (HttpURLConnection) new URL(adresse).openConnection();
            c.setConnectTimeout(Math.min(delaiSecondes, 4) * 1000);
            c.setReadTimeout(delaiSecondes * 1000);
            c.setUseCaches(false);
            c.setRequestProperty("User-Agent", "Animone3D/0.1");
            int code = c.getResponseCode();
            if (code < 200 || code >= 300) return null;
            InputStream in = c.getInputStream();
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] tampon = new byte[16384];
            int n;
            while ((n = in.read(tampon)) > 0) out.write(tampon, 0, n);
            in.close();
            return out.toByteArray();
        } catch (Throwable e) {
            return null;
        } finally {
            if (c != null) c.disconnect();
        }
    }

    /** POST d'un corps JSON (les parties en ligne, en_ligne.h) : renvoie la réponse si le serveur répond 2xx, sinon null. */
    public static byte[] httpPost(String adresse, byte[] corps, int delaiSecondes) {
        HttpURLConnection c = null;
        try {
            c = (HttpURLConnection) new URL(adresse).openConnection();
            c.setConnectTimeout(Math.min(delaiSecondes, 4) * 1000);
            c.setReadTimeout(delaiSecondes * 1000);
            c.setUseCaches(false);
            c.setDoOutput(true);
            c.setRequestMethod("POST");
            c.setRequestProperty("User-Agent", "Animone3D/0.1");
            c.setRequestProperty("Content-Type", "application/json");
            c.setFixedLengthStreamingMode(corps.length);
            OutputStream o = c.getOutputStream();
            o.write(corps);
            o.close();
            int code = c.getResponseCode();
            if (code < 200 || code >= 300) return null;
            InputStream in = c.getInputStream();
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] tampon = new byte[16384];
            int n;
            while ((n = in.read(tampon)) > 0) out.write(tampon, 0, n);
            in.close();
            return out.toByteArray();
        } catch (Throwable e) {
            return null;
        } finally {
            if (c != null) c.disconnect();
        }
    }

    /* ---- la mise à jour (source/maj.h), comme Animone 2D ---- */
    private static volatile long majFait = 0;
    /** 0 en cours, 1 installeur d'Android ouvert, 2 autorisation « sources inconnues » demandée, -1 raté */
    private static volatile int majFin = 0;

    public static long majApkFait() { return majFait; }
    public static int majApkFin() { return majFin; }

    /** Télécharge l'APK (dans le cache du jeu, servi à l'installeur par MajFichiers) puis ouvre l'installeur. */
    public static void majApk(final Activity act, final String adresse, final long taille) {
        majFait = 0;
        majFin = 0;
        new Thread(new Runnable() {
            public void run() {
                try {
                    // la première fois, Android demande d'autoriser Animone 3D à installer des applications
                    if (Build.VERSION.SDK_INT >= 26 && !act.getPackageManager().canRequestPackageInstalls()) {
                        final Intent r = new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + act.getPackageName()));
                        r.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                        act.runOnUiThread(new Runnable() { public void run() { act.startActivity(r); } });
                        majFin = 2;
                        return;
                    }
                    File d = new File(act.getCacheDir(), "maj");
                    d.mkdirs();
                    File tmp = new File(d, "animone3d.apk.tmp"), apk = MajFichiers.fichier(act);
                    HttpURLConnection c = (HttpURLConnection) new URL(adresse).openConnection();
                    c.setConnectTimeout(6000);
                    c.setReadTimeout(30000);
                    c.setUseCaches(false);
                    c.setRequestProperty("User-Agent", "Animone3D/0.1");
                    if (c.getResponseCode() != 200) { c.disconnect(); majFin = -1; return; }
                    InputStream in = c.getInputStream();
                    OutputStream out = new FileOutputStream(tmp);
                    byte[] tampon = new byte[65536];
                    int n;
                    while ((n = in.read(tampon)) > 0) { out.write(tampon, 0, n); majFait += n; }
                    out.close();
                    in.close();
                    c.disconnect();
                    if ((taille > 0 && tmp.length() != taille) || (apk.exists() && !apk.delete()) || !tmp.renameTo(apk)) {
                        tmp.delete();
                        majFin = -1;
                        return;
                    }
                    final Intent i = new Intent(Intent.ACTION_VIEW);
                    i.setDataAndType(MajFichiers.adresse(act), "application/vnd.android.package-archive");
                    i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
                    act.runOnUiThread(new Runnable() { public void run() {
                        try { act.startActivity(i); majFin = 1; } catch (Throwable e) { majFin = -1; }
                    } });
                } catch (Throwable e) {
                    majFin = -1;
                }
            }
        }).start();
    }
}
