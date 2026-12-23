// The signed catalog: downloaded, checked (signature, format, expiry, no older one), kept for the next start.
// An APK built with an offline bundle holds one in its assets, with the files of some applications
package dev.tsukini.xsuite;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.res.AssetManager;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import javax.net.ssl.HttpsURLConnection;

final class Feed {
    private static final String URL_CATALOG = "https://tsukini22.github.io/xsuite/catalog/catalog.json";
    private static final String DOCUMENT = "catalog.json";
    private static final String SIGNATURE = "catalog.json.sig";
    private static final String SEQUENCE = "sequence";
    private static final String NEXT_KEY = "next_key";
    private static final String BUNDLE = "bundle/";
    private static final int DOCUMENT_MAX = 4 * 1024 * 1024; // bytes
    private static final int SIGNATURE_SIZE = 64;
    private static final int TIMEOUT = 30000; // ms

    private final File _folder;
    private final SharedPreferences _state;
    private final AssetManager _assets;
    private boolean _bundled = false; // the catalog in use is the one of the bundle

    Feed(Context context) {
        this._assets = context.getAssets();
        this._folder = context.getFilesDir();
        this._state = context.getSharedPreferences("catalog", Context.MODE_PRIVATE);
    }

    static long now() {
        return System.currentTimeMillis() / 1000;
    }

    // The newest of the kept catalog and of the one of the bundle, null when there is none yet
    Catalog load() throws Exception {
        File document = new File(this._folder, DOCUMENT);
        File signature = new File(this._folder, SIGNATURE);
        Catalog kept = null;
        Catalog bundled = this.bundleCatalog();

        if (document.isFile() && signature.isFile())
            kept = this.check(read(new FileInputStream(document), DOCUMENT_MAX), read(new FileInputStream(signature), SIGNATURE_SIZE));
        this._bundled = bundled != null && (kept == null || kept.sequence < bundled.sequence);
        return this._bundled ? bundled : kept;
    }

    boolean bundled() {
        return this._bundled;
    }

    // Null: an APK without bundle
    private Catalog bundleCatalog() throws Exception {
        byte[] document;
        byte[] signature;

        try {
            document = read(this._assets.open(BUNDLE + DOCUMENT), DOCUMENT_MAX);
            signature = read(this._assets.open(BUNDLE + SIGNATURE), SIGNATURE_SIZE);
        } catch (FileNotFoundException e) {
            return null;
        }
        return this.check(document, signature);
    }

    private static String inBundle(Catalog.Release release) {
        return BUNDLE + "files/" + release.sha256 + "/" + release.file;
    }

    // The APK of this release is in the bundle
    boolean holds(Catalog.Release release) {
        try (InputStream in = this._assets.open(inBundle(release))) {
            return true;
        } catch (IOException e) {
            return false;
        }
    }

    // Download, checks, then the new catalog replaces the kept one
    Catalog refresh() throws Exception {
        byte[] document = download(URL_CATALOG, DOCUMENT_MAX);
        byte[] signature = download(URL_CATALOG + ".sig", SIGNATURE_SIZE);
        Catalog catalog = this.check(document, signature);

        // An older catalog, still signed, could be served again to hold an update back
        if (catalog.expires <= now()) throw new Exception("expired catalog");
        if (catalog.sequence < this._state.getLong(SEQUENCE, 0)) throw new Exception("older catalog than the last one");

        this.write(DOCUMENT, document);
        this.write(SIGNATURE, signature);
        this._bundled = false;
        SharedPreferences.Editor state = this._state.edit().putLong(SEQUENCE, catalog.sequence);
        if (!catalog.nextKey.isEmpty()) state.putString(NEXT_KEY, catalog.nextKey);
        state.apply();
        return catalog;
    }

    private Catalog check(byte[] document, byte[] signature) throws Exception {
        if (!Keys.signed(document, signature, Keys.BUILTIN, this._state.getString(NEXT_KEY, "")))
            throw new Exception("bad signature of the catalog");
        return Catalog.parse(new String(document, StandardCharsets.UTF_8));
    }

    private void write(String name, byte[] content) throws IOException {
        File part = new File(this._folder, name + ".part");

        try (OutputStream out = new FileOutputStream(part)) {
            out.write(content);
        }
        if (!part.renameTo(new File(this._folder, name))) throw new IOException("cannot keep " + name);
    }

    // Whole stream, refused over limit bytes; closed
    private static byte[] read(InputStream stream, int limit) throws IOException {
        try (InputStream in = stream) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[65536];

            for (int n; (n = in.read(buffer)) > 0;) {
                if (out.size() + n > limit) throw new IOException("the file is too big");
                out.write(buffer, 0, n);
            }
            return out.toByteArray();
        }
    }

    private static HttpsURLConnection open(String url) throws IOException {
        if (!url.startsWith("https://")) throw new IOException("not an https address");

        HttpsURLConnection connection = (HttpsURLConnection) new URL(url).openConnection();
        connection.setConnectTimeout(TIMEOUT);
        connection.setReadTimeout(TIMEOUT);
        connection.setRequestProperty("User-Agent", "xsuite");
        if (connection.getResponseCode() != 200) {
            int code = connection.getResponseCode();
            connection.disconnect();
            throw new IOException("HTTP " + code);
        }
        return connection;
    }

    private static byte[] download(String url, int limit) throws IOException {
        HttpsURLConnection connection = open(url);

        try {
            return read(connection.getInputStream(), limit);
        } finally {
            connection.disconnect();
        }
    }

    // The file of a release, from the bundle else from the network,
    // refused unless it has the size and the sha256 of the signed catalog
    void fetch(Catalog.Release release, File file) throws Exception {
        if (this.holds(release)) {
            try (InputStream in = this._assets.open(inBundle(release))) {
                copy(in, release, file);
            }
            return;
        }

        HttpsURLConnection connection = open(release.url);

        try (InputStream in = connection.getInputStream()) {
            copy(in, release, file);
        } finally {
            connection.disconnect();
        }
    }

    private static void copy(InputStream in, Catalog.Release release, File file) throws Exception {
        MessageDigest digest = MessageDigest.getInstance("SHA-256");

        try (OutputStream out = new FileOutputStream(file)) {
            byte[] buffer = new byte[65536];
            long size = 0;

            for (int n; (n = in.read(buffer)) > 0;) {
                size += n;
                if (size > release.size) throw new Exception("the file is bigger than announced");
                out.write(buffer, 0, n);
                digest.update(buffer, 0, n);
            }
            if (size != release.size) throw new Exception("the download is incomplete");
        }

        StringBuilder sum = new StringBuilder();
        for (byte b: digest.digest()) sum.append(String.format("%02x", b & 0xff));
        if (!release.sha256.equals(sum.toString())) throw new Exception("the downloaded file does not match its sha256");
    }
}
