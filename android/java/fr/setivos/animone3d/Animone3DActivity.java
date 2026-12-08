package fr.setivos.animone3d;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;

import org.libsdl.app.SDLActivity;

/** Activité du jeu : celle de SDL, plus un téléchargement HTTP appelé depuis le code C (plat.h, httpGet). */
public class Animone3DActivity extends SDLActivity {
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
}
