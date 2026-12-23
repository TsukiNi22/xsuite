// The applications on the device: installed version, install and removal, each confirmed by the system
package dev.tsukini.xsuite;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageInstaller;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import io.github.tsukini22.x.shell.InstallReceiver;
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;
import java.io.OutputStream;

final class Installs {
    private static final String ID_PREFIX = "dev.tsukini."; // of the applications of the suite

    private final Context _context;
    private final SharedPreferences _packages; // application -> package, read from the APK it gave

    private final Feed _feed; // gives the files of the releases

    Installs(Context context, Feed feed) {
        this._context = context;
        this._feed = feed;
        this._packages = context.getSharedPreferences("packages", Context.MODE_PRIVATE);
    }

    String packageOf(String name) {
        return this._packages.getString(name, ID_PREFIX + name.replace('-', '_'));
    }

    // Null: not installed
    String version(String name) {
        try {
            PackageInfo info = this._context.getPackageManager().getPackageInfo(this.packageOf(name), 0);
            return info.versionName == null ? "" : info.versionName;
        } catch (PackageManager.NameNotFoundException e) {
            return null;
        }
    }

    // Download or copy of the bundle, checks, then the installer of the system asks the user; an update signed by another key is refused by it
    void install(String name, Catalog.Release release) throws Exception {
        File apk = new File(this._context.getCacheDir(), name + ".apk");

        try {
            this._feed.fetch(release, apk);
            PackageInfo info = this._context.getPackageManager().getPackageArchiveInfo(apk.getPath(), 0);
            if (info == null) throw new Exception("the downloaded file is not an application");
            this._packages.edit().putString(name, info.packageName).apply();
            this.commit(info.packageName, apk);
        } finally {
            apk.delete(); // the session holds its own copy
        }
    }

    private void commit(String packageName, File apk) throws Exception {
        PackageInstaller installer = this._context.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionParams params = new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);

        params.setAppPackageName(packageName);
        int id = installer.createSession(params);
        try (PackageInstaller.Session session = installer.openSession(id)) {
            try (InputStream in = new FileInputStream(apk); OutputStream out = session.openWrite("app.apk", 0, apk.length())) {
                byte[] buffer = new byte[65536];
                for (int n; (n = in.read(buffer)) > 0;) out.write(buffer, 0, n);
                session.fsync(out);
            }
            // The receiver of the libx shell opens the confirmation screen or tells the error
            Intent intent = new Intent(this._context, InstallReceiver.class);
            int flags = PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0);
            session.commit(PendingIntent.getBroadcast(this._context, id, intent, flags).getIntentSender());
        }
    }

    // False: nothing to open
    boolean open(String name) {
        Intent intent = this._context.getPackageManager().getLaunchIntentForPackage(this.packageOf(name));
        if (intent == null) return false;
        this._context.startActivity(intent);
        return true;
    }

    void remove(String name) {
        this._context.startActivity(new Intent(Intent.ACTION_DELETE, Uri.parse("package:" + this.packageOf(name))));
    }
}
