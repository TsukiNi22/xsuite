/* xsuite web page: shows the state of the panel, asks every change to the server and its confirmation here */
"use strict";

(function (x) {
    const FAST = 700; // ms between two reads while something runs
    const SLOW = 3000;
    const opened = new Set(); // applications with their details open

    let state = null;
    let timer = null;
    let filter = "";
    let switched = false; // the theme switch is in place

    const label = key => (state ? state.labels[key] : "");

    async function call(path, parameters, method) {
        const query = new URLSearchParams(parameters || {}).toString();
        const response = await fetch(query ? `${path}?${query}` : path, { method: method || "GET" });

        if (!response.ok) throw Object.assign(new Error(String(response.status)), { status: response.status });
        return response.json();
    }

    const post = (path, parameters) => call(path, parameters, "POST");

    function lost(error) {
        clearTimeout(timer);
        const text = error.status === 403 && state ? label("lost") : String(error.message);
        x.$("#notices").replaceChildren(x.h("div", { class: "callout danger", role: "alert", text }));
    }

    async function poll() {
        clearTimeout(timer);
        try {
            const read = await call("/api/state", state ? { since: state.version } : {});

            if (!read.unchanged) {
                state = read;
                render();
            }
            timer = setTimeout(poll, state.task ? FAST : SLOW);
        } catch (error) {
            lost(error);
        }
    }

    /* The next read takes everything: what was shown may be out of date */
    function again() {
        if (state) state.version = 0;
        return poll();
    }

    async function act(work) {
        try {
            await work();
        } catch (error) {
            lost(error);
            return;
        }
        await again();
    }

    /* What the server proposes is shown, then accepted or dropped */
    function confirm(path, parameters, danger) {
        return act(async () => {
            const proposal = await post(path, parameters);
            const actions = [{ label: label("cancel"), value: false, focus: true }];

            if (proposal.id) actions.push({ label: label("run"), value: true, kind: danger ? "danger" : "primary" });
            const yes = await x.modal({ title: proposal.title, body: x.h("pre", { class: "lines", text: proposal.lines.join("\n") }), actions });

            if (yes) await post("/api/accept", { id: proposal.id });
            else await post("/api/discard");
        });
    }

    const change = (request, app) => confirm("/api/propose", { request, app: app || "" }, request === "remove");

    /* How the updates of one application happen; the time only matters for the scheduled ones */
    function policies(app) {
        const [mode, ...rest] = app.policy.split(" ");
        const ask = policy => confirm("/api/policy", { app: app.name, policy }, false);
        const modes = ["manual", "notify", "scheduled", "triggered", "automatic"].map(id => ({ id, label: label(id) }));
        const row = x.h("div", { class: "row" }, x.h("span", { class: "muted", text: label("policy") }), x.segmented(modes, mode, ask));

        if (mode === "scheduled") {
            const time = x.h("input", { type: "text", class: "input", value: rest.join(" "), "aria-label": label("time"), title: label("time"), disabled: Boolean(state.task) });

            time.addEventListener("change", () => ask(`scheduled ${time.value.trim()}`));
            row.append(time);
        }
        return row;
    }

    function tell(path, parameters) {
        return act(async () => {
            const answer = await post(path, parameters);

            if (answer.message) x.toast(answer.message, "warn", 6000);
        });
    }

    const button = (text, kind, run) => x.h("button", { type: "button", class: `btn ${kind}`, text, onclick: run, disabled: Boolean(state.task) });

    function buttons(app) {
        const asked = (request, key, kind) => button(label(key), kind, () => change(request, app.name));

        if (app.state === "not-installed" || app.state === "not-released") {
            const install = app.state === "not-installed" ? [asked("install", "install", "primary")] : [];
            // The sources are built from a release
            return app.buildable ? [...install, asked("build", "build", "")] : install;
        }

        const list = [];

        if (app.kind !== "library") list.push(button(label("launch"), "", () => tell("/api/launch", { app: app.name })));
        if (app.state === "outdated") list.push(asked("update", "update", "primary"));
        list.push(asked("rollback", "rollback", "ghost"), asked("remove", "remove", "danger"));
        return list;
    }

    function card(app) {
        const channels = x.segmented([{ id: "stable", label: "stable" }, { id: "pre", label: "pre" }], app.channel,
            channel => tell("/api/follow", { app: app.name, channel }));
        const details = x.h("details", { open: opened.has(app.name) },
            x.h("summary", { text: label("details") }),
            x.h("pre", { text: app.details.join("\n") }));

        details.addEventListener("toggle", () => {
            if (details.open) opened.add(app.name);
            else opened.delete(app.name);
        });
        return x.h("article", { class: app.needsNetwork ? "card greyed" : "card" },
            x.h("div", { class: "card-head" }, x.h("h2", { text: app.name }), x.h("span", { class: `badge ${app.tone}`, text: app.stateText })),
            x.h("div", { class: "card-body" },
                x.h("p", { text: app.summary }),
                x.h("p", { class: "muted", text: [app.versionText, app.serviceText].filter(Boolean).join(" · ") }),
                x.h("div", { class: "row" }, buttons(app), x.h("span", { class: "spacer" }), channels),
                app.policy ? policies(app) : null,
                details));
    }

    function header() {
        const working = x.$("#working");
        const field = x.$("#filter");
        const actions = x.$("#actions");

        working.hidden = !state.task;
        working.textContent = label("working");
        field.placeholder = label("filter");
        field.setAttribute("aria-label", label("filter"));

        if (!switched) {
            x.i18n.set(state.language);
            /* The theme of the settings, until one is chosen on this page */
            if (!x.store.get("x.theme", "") && (state.theme === "light" || state.theme === "dark")) document.documentElement.dataset.theme = state.theme;
            actions.append(x.h("span", { id: "changes", class: "row" }), x.themeSwitch());
            switched = true;
        }
        x.$("#changes").replaceChildren(
            button(label("refresh"), "", () => act(() => post("/api/refresh"))),
            button(label("update-all"), "primary", () => change("update-all")));
    }

    function apps() {
        const wanted = filter.trim().toLowerCase();
        const shown = state.apps.filter(app => `${app.name} ${app.summary}`.toLowerCase().includes(wanted));

        x.$("#apps").replaceChildren(...(shown.length ? shown.map(card) : [x.h("p", { class: "empty", text: label("empty") })]));
    }

    function render() {
        const notices = state.problems.map(text => x.h("div", { class: "callout warn", text }));
        const log = x.$("#log");

        if (state.succeeded !== undefined && !state.task) {
            notices.unshift(x.h("div", { class: `callout ${state.succeeded ? "" : "danger"}`, text: label(state.succeeded ? "done" : "failed") }));
        }
        x.$("#notices").replaceChildren(...notices);
        header();
        apps();
        log.hidden = !state.log.length;
        log.textContent = state.log.join("\n");
        log.scrollTop = log.scrollHeight;
    }

    x.$("#filter").addEventListener("input", event => {
        filter = event.target.value;
        if (state) apps();
    });
    poll();
})(window.x);
