// The applications of a catalog document which give an Android package (the format of the hub)
package dev.tsukini.xsuite;

import java.util.ArrayList;
import java.util.List;
import java.util.regex.Pattern;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

final class Catalog {
    private static final int FORMAT = 1;
    private static final long APK_MAX = 500L * 1024 * 1024; // bytes
    private static final Pattern NAME = Pattern.compile("[a-z0-9_-]{1,64}");
    private static final Pattern SHA256 = Pattern.compile("[0-9a-f]{64}");

    static final class Release {
        String version = "";
        String date = "";
        String notes = "";
        boolean pre = false;
        String file = ""; // name of the APK
        String url = ""; // of the APK
        String sha256 = "";
        long size = 0;
    }

    static final class Entry {
        String name = "";
        String summary = "";
        final List<Release> releases = new ArrayList<>(); // newest first, each with its APK

        // pre: the newest release, else the newest stable one; null: none
        Release latest(boolean pre) {
            for (Release release: this.releases)
                if (pre || !release.pre) return release;
            return null;
        }
    }

    long expires = 0; // unix time, seconds: nothing installed from it after
    long sequence = 0; // grows with each build
    String nextKey = ""; // public key announced to replace the signing one
    final List<Entry> entries = new ArrayList<>();

    private Catalog() {}

    static Catalog parse(String text) throws JSONException {
        JSONObject root = new JSONObject(text);
        if (root.getInt("format") != FORMAT) throw new JSONException("unknown catalog format");

        Catalog catalog = new Catalog();
        long generated = root.getLong("generated");
        catalog.expires = root.getLong("expires");
        catalog.sequence = root.getLong("sequence");
        catalog.nextKey = root.optString("next_key", "");
        if (catalog.expires <= generated) throw new JSONException("catalog expired before being made");

        JSONArray apps = root.getJSONArray("apps");
        for (int i = 0; i < apps.length(); ++i) {
            Entry entry = entry(apps.getJSONObject(i));
            if (entry != null) catalog.entries.add(entry);
        }
        return catalog;
    }

    // Null: a library, or nothing to install on Android
    private static Entry entry(JSONObject value) throws JSONException {
        JSONObject manifest = value.getJSONObject("manifest");
        JSONObject packages = manifest.optJSONObject("packages");
        JSONObject android = packages == null ? null : packages.optJSONObject("android");
        String asset = android == null ? "" : android.optString("asset", "");
        if (asset.isEmpty() || "library".equals(value.optString("kind"))) return null;

        Entry entry = new Entry();
        entry.name = manifest.getString("name");
        entry.summary = manifest.optString("summary", "");
        if (!NAME.matcher(entry.name).matches()) throw new JSONException("bad application name in the catalog");

        JSONArray releases = value.optJSONArray("releases");
        for (int i = 0; releases != null && i < releases.length(); ++i) {
            Release release = release(releases.getJSONObject(i), asset);
            if (release != null) entry.releases.add(release);
        }
        return entry; // without a release: listed as not released yet
    }

    // Null: the release does not ship the APK
    private static Release release(JSONObject value, String asset) throws JSONException {
        JSONArray assets = value.optJSONArray("assets");

        for (int i = 0; assets != null && i < assets.length(); ++i) {
            JSONObject file = assets.getJSONObject(i);
            if (!asset.equals(file.optString("name"))) continue;

            Release release = new Release();
            release.version = value.getString("version");
            release.date = value.optString("date", "");
            release.notes = value.optString("notes", "");
            release.pre = value.optBoolean("pre", false);
            release.file = asset;
            release.url = file.getString("url");
            release.sha256 = file.getString("sha256");
            release.size = file.getLong("size");
            if (!release.url.startsWith("https://") || !SHA256.matcher(release.sha256).matches() || release.size <= 0 || release.size > APK_MAX)
                throw new JSONException("bad file in the catalog: " + asset);
            // A name of the bundle of the assets: no folder in it
            if (asset.indexOf('/') >= 0 || asset.startsWith(".")) throw new JSONException("bad file name in the catalog: " + asset);
            return release;
        }
        return null;
    }
}
