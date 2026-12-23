// The hub on Android: the applications of the catalog, installed and latest versions, install, open, remove
package dev.tsukini.xsuite;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.SharedPreferences;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import io.github.tsukini22.x.shell.Ui;
import io.github.tsukini22.x.shell.Versions;
import java.text.DateFormat;
import java.util.Date;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class HubActivity extends Activity {
    private final Handler _ui = new Handler(Looper.getMainLooper());
    private final ExecutorService _worker = Executors.newSingleThreadExecutor(); // one download at a time
    private Feed _feed;
    private Installs _installs;
    private SharedPreferences _channels; // application -> true: pre-releases too
    private Catalog _catalog; // null: none yet
    private String _message = "";
    private boolean _busy = false;
    private Ui.Colors _colors; // of the theme of the system, read by render

    private interface Work {
        void run() throws Exception;
    }

    // ---------------------------------------------------------------- //
    // Life cycle

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        this._feed = new Feed(this);
        this._installs = new Installs(this, this._feed);
        this._channels = this.getSharedPreferences("channels", MODE_PRIVATE);
        try {
            this._catalog = this._feed.load();
        } catch (Exception e) {
            this._message = text(e);
        }
        this.refresh();
    }

    // The versions change outside of the application: the confirmations of the system, other stores
    @Override
    protected void onResume() {
        super.onResume();
        this.render();
    }

    @Override
    protected void onDestroy() {
        this._worker.shutdown();
        super.onDestroy();
    }

    // ---------------------------------------------------------------- //
    // Work

    private static String text(Exception e) {
        return e.getMessage() == null ? e.toString() : e.getMessage();
    }

    private void start(String message, Work work) {
        if (this._busy) return;
        this._busy = true;
        this._message = message;
        this.render();
        this._worker.execute(() -> {
            String error = "";
            try {
                work.run();
            } catch (Exception e) {
                error = text(e);
            }
            final String result = error;
            this._ui.post(() -> {
                this._busy = false;
                this._message = result;
                if (!this.isDestroyed()) this.render();
            });
        });
    }

    private void refresh() {
        this.start(Ui.tr("Refreshing the catalog...", "Actualisation du catalogue..."), () -> {
            Catalog catalog = this._feed.refresh();
            this._ui.post(() -> this._catalog = catalog);
        });
    }

    private void install(Catalog.Entry entry, Catalog.Release release) {
        this.start(Ui.tr("Downloading ", "Téléchargement de ") + entry.name + " " + release.version + "...",
            () -> this._installs.install(entry.name, release));
    }

    // ---------------------------------------------------------------- //
    // Screen

    private TextView label(String value, int color, int size) {
        return Ui.text(this, value, color, size);
    }

    private GradientDrawable box(int fill, int border) {
        GradientDrawable box = new GradientDrawable();

        box.setColor(fill);
        box.setStroke(Ui.dp(this, 1), border);
        box.setCornerRadius(Ui.dp(this, 4));
        return box;
    }

    // The button of the shell, flat with a border as the xsuite look wants
    private Button button(String value, boolean main, Runnable action) {
        int fill = main ? this._colors.accent : this._colors.surface;
        Button button = Ui.button(this, value, main ? this._colors.onAccent : this._colors.text, fill);

        button.setBackground(this.box(fill, main ? this._colors.accent : this._colors.border));
        button.setEnabled(!this._busy);
        button.setOnClickListener(view -> action.run());
        return button;
    }

    // Full width, the height it needs, `above` dp under the previous one
    private LinearLayout.LayoutParams row(int above) {
        return Ui.row(this, 0, above);
    }

    private void render() {
        this._colors = Ui.colors(this);

        LinearLayout list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        list.setPadding(Ui.dp(this, 16), Ui.dp(this, 16), Ui.dp(this, 16), Ui.dp(this, 16));

        TextView title = this.label("xsuite", this._colors.accent, 24);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        list.addView(title, this.row(0));
        if (!this._message.isEmpty()) list.addView(this.label(this._message, this._busy ? this._colors.muted : this._colors.warn, 14), this.row(8));
        list.addView(this.button(Ui.tr("Refresh", "Actualiser"), false, this::refresh), this.row(8));

        if (this._catalog != null) {
            boolean expired = this._catalog.expires <= Feed.now();
            if (expired) {
                String date = DateFormat.getDateInstance().format(new Date(this._catalog.expires * 1000));
                String left = this._feed.bundled()
                    ? Ui.tr("only removal and the files of the bundle are possible", "seuls la suppression et les fichiers du lot sont possibles")
                    : Ui.tr("only removal is possible", "seule la suppression est possible");
                list.addView(this.label(Ui.tr("Catalog expired on ", "Catalogue expiré le ") + date + Ui.tr(": ", " : ") + left,
                    this._colors.warn, 14), this.row(8));
            }
            for (Catalog.Entry entry: this._catalog.entries)
                list.addView(this.card(entry, expired), this.row(12));
            if (this._catalog.entries.isEmpty())
                list.addView(this.label(Ui.tr("No application for Android yet", "Aucune application pour Android pour le moment"), this._colors.muted, 14), this.row(12));
        }

        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(this._colors.bg);
        scroll.setFitsSystemWindows(true);
        scroll.addView(list);
        this.setContentView(scroll);
    }

    private View card(Catalog.Entry entry, boolean expired) {
        boolean pre = this._channels.getBoolean(entry.name, false);
        Catalog.Release latest = entry.latest(pre);
        String installed = this._installs.version(entry.name);
        boolean held = latest != null && this._feed.holds(latest);
        // Out of the bundle: greyed, still installable with the network
        boolean released = !entry.releases.isEmpty(); // none ships the APK yet
        boolean greyed = this._feed.bundled() && released && installed == null && !held;

        LinearLayout card = new LinearLayout(this);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(Ui.dp(this, 12), Ui.dp(this, 12), Ui.dp(this, 12), Ui.dp(this, 12));
        card.setBackground(this.box(this._colors.surface, this._colors.border));

        TextView name = this.label(entry.name, greyed ? this._colors.muted : this._colors.text, 18);
        name.setTypeface(Typeface.DEFAULT_BOLD);
        card.addView(name, this.row(0));
        card.addView(this.label(entry.summary, this._colors.muted, 14), this.row(2));

        String here = installed != null ? Ui.tr("installed ", "installé ") + installed
            : released ? Ui.tr("not installed", "non installé") : Ui.tr("not released yet", "pas encore publié");
        if (greyed) here = Ui.tr("needs the network", "réseau requis");
        String there = latest != null ? " · " + Ui.tr("latest ", "dernière ") + latest.version + (latest.pre ? " (pre)" : "")
            : released ? " · " + Ui.tr("no stable release", "aucune version stable") : "";
        // The version of an APK ends with its build number: more than the tag, never an update
        boolean outdated = installed != null && latest != null && Versions.compare(latest.version, installed) > 0;
        int tone = outdated ? this._colors.warn : greyed ? this._colors.muted : this._colors.text;
        card.addView(this.label(here + there, tone, 14), this.row(6));

        LinearLayout actions = new LinearLayout(this);
        // Nothing is installed from a catalog past its date, the files of the bundle apart
        if (latest != null && (!expired || held) && (installed == null || outdated))
            actions.addView(this.button(installed == null ? Ui.tr("Install", "Installer") : Ui.tr("Update", "Mettre à jour"), true, () -> this.install(entry, latest)));
        if (installed != null) {
            actions.addView(this.button(Ui.tr("Open", "Ouvrir"), false, () -> {
                if (!this._installs.open(entry.name)) this._message = Ui.tr("Nothing to open in ", "Rien à ouvrir dans ") + entry.name;
                this.render();
            }));
            actions.addView(this.button(Ui.tr("Remove", "Supprimer"), false, () -> this._installs.remove(entry.name)));
        }
        card.addView(actions, this.row(8));

        LinearLayout more = new LinearLayout(this);
        if (latest != null) more.addView(this.button(Ui.tr("Notes", "Notes"), false, () -> this.notes(entry.name, latest)));
        more.addView(this.button(pre ? Ui.tr("Channel: pre", "Canal : pre") : Ui.tr("Channel: stable", "Canal : stable"), false, () -> {
            this._channels.edit().putBoolean(entry.name, !pre).apply();
            this.render();
        }));
        card.addView(more, this.row(4));
        return card;
    }

    private void notes(String name, Catalog.Release release) {
        new AlertDialog.Builder(this)
            .setTitle(name + " " + release.version)
            .setMessage(release.date + "\n\n" + release.notes)
            .setPositiveButton(android.R.string.ok, null)
            .show();
    }
}
