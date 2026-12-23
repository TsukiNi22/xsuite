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
import android.util.TypedValue;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import io.github.tsukini22.x.shell.Versions;
import java.text.DateFormat;
import java.util.Date;
import java.util.Locale;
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

    private static String tr(String en, String fr) {
        return Locale.getDefault().getLanguage().equals("fr") ? fr : en;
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
        this.start(tr("Refreshing the catalog...", "Actualisation du catalogue..."), () -> {
            Catalog catalog = this._feed.refresh();
            this._ui.post(() -> this._catalog = catalog);
        });
    }

    private void install(Catalog.Entry entry, Catalog.Release release) {
        this.start(tr("Downloading ", "Téléchargement de ") + entry.name + " " + release.version + "...",
            () -> this._installs.install(entry.name, release));
    }

    // ---------------------------------------------------------------- //
    // Screen

    private int dp(int value) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value, this.getResources().getDisplayMetrics());
    }

    private TextView label(String value, int color, int size) {
        TextView view = new TextView(this);

        view.setText(value);
        view.setTextColor(this.getColor(color));
        view.setTextSize(size);
        return view;
    }

    private GradientDrawable box(int fill, int border) {
        GradientDrawable box = new GradientDrawable();

        box.setColor(this.getColor(fill));
        box.setStroke(this.dp(1), this.getColor(border));
        box.setCornerRadius(this.dp(4));
        return box;
    }

    private Button button(String value, boolean main, Runnable action) {
        Button button = new Button(this);

        button.setText(value);
        button.setAllCaps(false);
        button.setTextColor(this.getColor(main ? R.color.xs_on_accent : R.color.xs_text));
        button.setBackground(this.box(main ? R.color.xs_accent : R.color.xs_surface, main ? R.color.xs_accent : R.color.xs_border));
        button.setEnabled(!this._busy);
        button.setOnClickListener(view -> action.run());
        return button;
    }

    private static LinearLayout.LayoutParams row(int above) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);

        params.topMargin = above;
        return params;
    }

    private void render() {
        LinearLayout list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        list.setPadding(this.dp(16), this.dp(16), this.dp(16), this.dp(16));

        TextView title = this.label("xsuite", R.color.xs_accent, 24);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        list.addView(title, row(0));
        if (!this._message.isEmpty()) list.addView(this.label(this._message, this._busy ? R.color.xs_muted : R.color.xs_warn, 14), row(this.dp(8)));
        list.addView(this.button(tr("Refresh", "Actualiser"), false, this::refresh), row(this.dp(8)));

        if (this._catalog != null) {
            boolean expired = this._catalog.expires <= Feed.now();
            if (expired) {
                String date = DateFormat.getDateInstance().format(new Date(this._catalog.expires * 1000));
                String left = this._feed.bundled()
                    ? tr("only removal and the files of the bundle are possible", "seuls la suppression et les fichiers du lot sont possibles")
                    : tr("only removal is possible", "seule la suppression est possible");
                list.addView(this.label(tr("Catalog expired on ", "Catalogue expiré le ") + date + tr(": ", " : ") + left,
                    R.color.xs_warn, 14), row(this.dp(8)));
            }
            for (Catalog.Entry entry: this._catalog.entries)
                list.addView(this.card(entry, expired), row(this.dp(12)));
            if (this._catalog.entries.isEmpty())
                list.addView(this.label(tr("No application for Android yet", "Aucune application pour Android pour le moment"), R.color.xs_muted, 14), row(this.dp(12)));
        }

        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(this.getColor(R.color.xs_bg));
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
        card.setPadding(this.dp(12), this.dp(12), this.dp(12), this.dp(12));
        card.setBackground(this.box(R.color.xs_surface, R.color.xs_border));

        TextView name = this.label(entry.name, greyed ? R.color.xs_muted : R.color.xs_text, 18);
        name.setTypeface(Typeface.DEFAULT_BOLD);
        card.addView(name, row(0));
        card.addView(this.label(entry.summary, R.color.xs_muted, 14), row(this.dp(2)));

        String here = installed != null ? tr("installed ", "installé ") + installed
            : released ? tr("not installed", "non installé") : tr("not released yet", "pas encore publié");
        if (greyed) here = tr("needs the network", "réseau requis");
        String there = latest != null ? " · " + tr("latest ", "dernière ") + latest.version + (latest.pre ? " (pre)" : "")
            : released ? " · " + tr("no stable release", "aucune version stable") : "";
        // The version of an APK ends with its build number: more than the tag, never an update
        boolean outdated = installed != null && latest != null && Versions.compare(latest.version, installed) > 0;
        int tone = outdated ? R.color.xs_warn : greyed ? R.color.xs_muted : R.color.xs_text;
        card.addView(this.label(here + there, tone, 14), row(this.dp(6)));

        LinearLayout actions = new LinearLayout(this);
        // Nothing is installed from a catalog past its date, the files of the bundle apart
        if (latest != null && (!expired || held) && (installed == null || outdated))
            actions.addView(this.button(installed == null ? tr("Install", "Installer") : tr("Update", "Mettre à jour"), true, () -> this.install(entry, latest)));
        if (installed != null) {
            actions.addView(this.button(tr("Open", "Ouvrir"), false, () -> {
                if (!this._installs.open(entry.name)) this._message = tr("Nothing to open in ", "Rien à ouvrir dans ") + entry.name;
                this.render();
            }));
            actions.addView(this.button(tr("Remove", "Supprimer"), false, () -> this._installs.remove(entry.name)));
        }
        card.addView(actions, row(this.dp(8)));

        LinearLayout more = new LinearLayout(this);
        if (latest != null) more.addView(this.button(tr("Notes", "Notes"), false, () -> this.notes(entry.name, latest)));
        more.addView(this.button(pre ? tr("Channel: pre", "Canal : pre") : tr("Channel: stable", "Canal : stable"), false, () -> {
            this._channels.edit().putBoolean(entry.name, !pre).apply();
            this.render();
        }));
        card.addView(more, row(this.dp(4)));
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
