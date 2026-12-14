package fr.setivos.animone3d;

import java.io.File;
import java.io.FileNotFoundException;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

/** Donne à l'installeur d'Android la nouvelle APK téléchargée par le jeu (Animone3DActivity.majApk), et rien d'autre.
    Déclaré dans le manifeste par android/preparer.py (non exporté : seul l'installeur y a accès, le temps de l'installation). */
public class MajFichiers extends ContentProvider {
    static final String AUTORITE = "fr.setivos.animone3d.maj";

    static File fichier(Context ctx) { return new File(new File(ctx.getCacheDir(), "maj"), "animone3d.apk"); }
    static Uri adresse(Context ctx) { return Uri.parse("content://" + AUTORITE + "/animone3d.apk"); }

    @Override public boolean onCreate() { return true; }

    @Override public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (!"animone3d.apk".equals(uri.getLastPathSegment())) throw new FileNotFoundException(uri.toString());
        return ParcelFileDescriptor.open(fichier(getContext()), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override public String getType(Uri uri) { return "application/vnd.android.package-archive"; }

    @Override public Cursor query(Uri uri, String[] colonnes, String sel, String[] args, String tri) {
        if (colonnes == null) colonnes = new String[] {OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        MatrixCursor c = new MatrixCursor(colonnes);
        Object[] ligne = new Object[colonnes.length];
        for (int i = 0; i < colonnes.length; i++) {
            if (OpenableColumns.DISPLAY_NAME.equals(colonnes[i])) ligne[i] = "animone3d.apk";
            else if (OpenableColumns.SIZE.equals(colonnes[i])) ligne[i] = fichier(getContext()).length();
        }
        c.addRow(ligne);
        return c;
    }

    @Override public Uri insert(Uri uri, ContentValues v) { return null; }
    @Override public int delete(Uri uri, String sel, String[] args) { return 0; }
    @Override public int update(Uri uri, ContentValues v, String sel, String[] args) { return 0; }
}
