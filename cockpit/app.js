// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// The Cockpit page: PlankSaver's choices, in ~/.config/planksaverrc of the user signed in to Cockpit.
// PlankSaver watches that file, so a change here applies on the TV at once. "Show it now" asks the
// part running in the user's session to show the screen saver.

"use strict";

const $ = selector => document.querySelector(selector);

let user = null;
let settingsFile = null;
let settings = null;    // { section: { key: value } }, as the file has them
let userEnviron = [];
let picturesFolder = "";  // the user's Pictures folder, the default
let folders = [];        // folders likely to hold pictures
let pictureOfTheDay = false;  // Plasma's Picture of the Day wallpaper is installed

// Light or dark, as Cockpit's own setting says
function applyTheme() {
    const style = localStorage.getItem("shell:style") || "auto";
    const dark = style === "dark" ||
        (style === "auto" && window.matchMedia("(prefers-color-scheme: dark)").matches);
    document.documentElement.classList.toggle("dark", dark);
}
applyTheme();
window.addEventListener("storage", event => { if (event.key === "shell:style") applyTheme(); });
window.matchMedia("(prefers-color-scheme: dark)").addEventListener("change", applyTheme);

// --- The settings file ---------------------------------------------------------------------------

// The INI file Qt writes: [Section] then Key=value lines
function parseIni(text) {
    const sections = {};
    let current = null;
    for (const raw of (text || "").split("\n")) {
        const line = raw.trim();
        if (line.length === 0 || line.startsWith(";") || line.startsWith("#")) continue;
        const header = line.match(/^\[(.+)\]$/);
        if (header) {
            current = sections[header[1]] = sections[header[1]] || {};
        } else if (current && line.includes("=")) {
            const at = line.indexOf("=");
            current[line.slice(0, at).trim()] = line.slice(at + 1).trim();
        }
    }
    return sections;
}

function writeIni(sections) {
    return Object.entries(sections)
        .map(([name, keys]) => `[${name}]\n` + Object.entries(keys).map(([key, value]) => `${key}=${value}\n`).join(""))
        .join("\n");
}

function value(key, fallback, section = "Saver") {
    const found = settings[section]?.[key];
    return found === undefined ? fallback : found;
}

function number(key, fallback, lowest, highest) {
    const found = parseInt(value(key, fallback), 10);
    return Number.isNaN(found) ? fallback : Math.min(highest, Math.max(lowest, found));
}

// Saves one choice, keeping everything else in the file as it is
async function save(key, newValue, section = "Saver") {
    await saveMany(section, { [key]: newValue });
}

async function saveMany(section, values) {
    try {
        settings = parseIni(await settingsFile.read());
        settings[section] = Object.assign({}, settings[section], Object.fromEntries(Object.entries(values).map(([k, v]) => [k, String(v)])));
        await settingsFile.replace(writeIni(settings));
        showAlert("Saved. It applies on the TV at once.", "success");
        setTimeout(() => { if ($("#alert").classList.contains("success")) $("#alert").hidden = true; }, 2500);
    } catch (ex) {
        showAlert(`Couldn't save: ${ex.message || ex}`);
    }
}

// --- The user's session --------------------------------------------------------------------------

async function inSession(args) {
    return cockpit.spawn(args, { err: "message", environ: userEnviron });
}

// Whether PlankSaver runs in the user's session
async function running() {
    try {
        await inSession(["busctl", "--user", "--no-pager", "status", "io.github.plankstream.PlankSaver"]);
        return true;
    } catch {
        return false;
    }
}

async function showNow() {
    try {
        await inSession(["busctl", "--user", "call", "io.github.plankstream.PlankSaver", "/Saver",
                         "io.github.plankstream.PlankSaver", "Show"]);
        showAlert("It shows on the TV now. Any key on the remote takes it away.", "success");
    } catch (ex) {
        showAlert(`Couldn't show it: ${ex.message || ex}`);
    }
}

// The user's Pictures folder, as the desktop names it, and folders likely to hold pictures: its folders
// inside, and drives and network shares mounted on the computer
async function findFolders() {
    let pictures = `${user.home}/Pictures`;
    try {
        const dirs = await cockpit.file(`${user.home}/.config/user-dirs.dirs`).read();
        const line = (dirs || "").split("\n").find(l => l.startsWith("XDG_PICTURES_DIR="));
        if (line) pictures = line.slice(17).replace(/^"|"$/g, "").replace("$HOME", user.home);
    } catch { /* the default stays */ }
    picturesFolder = pictures;
    try {
        const out = await cockpit.spawn(["sh", "-c",
            'for d in "$1"/*/ "/run/media/$2"/*/ /media/*/ /mnt/*/; do [ -d "$d" ] && printf "%s\\n" "${d%/}"; done; true',
            "-", pictures, user.name], { err: "ignore" });
        folders = [pictures, ...out.split("\n").filter(line => line.length > 0)];
    } catch {
        folders = [pictures];
    }
}

async function checkPictureOfTheDay() {
    try {
        await cockpit.spawn(["sh", "-c", "ls /usr/lib*/qt6/qml/org/kde/plasma/wallpapers/potd/qmldir"], { err: "ignore" });
        pictureOfTheDay = true;
    } catch {
        pictureOfTheDay = false;
    }
}

// --- Showing -------------------------------------------------------------------------------------

function element(tag, attributes = {}, ...children) {
    const node = document.createElement(tag);
    for (const [key, attribute] of Object.entries(attributes)) {
        if (key === "class") node.className = attribute;
        else if (key.startsWith("on")) node.addEventListener(key.slice(2), attribute);
        else if (attribute === true) node.setAttribute(key, "");
        else if (attribute !== false && attribute !== null && attribute !== undefined) node.setAttribute(key, attribute);
    }
    for (const child of children.flat()) {
        if (child !== null && child !== undefined && child !== false)
            node.append(child instanceof Node ? child : document.createTextNode(String(child)));
    }
    return node;
}

function rowText(title, description) {
    return element("span", { class: "row-text" },
        element("span", { class: "row-title" }, title),
        description ? element("span", { class: "muted small" }, description) : null);
}

function switchRow({ title, description = "", checked, onChange }) {
    const input = element("input", { type: "checkbox", class: "switch" });
    input.checked = checked;
    input.addEventListener("change", () => onChange(input.checked));
    return element("label", { class: "row" }, rowText(title, description), input);
}

function selectRow({ title, description = "", options, selected, onChange }) {
    const select = element("select", { class: "filter narrow" },
        options.map(([optionValue, label]) => element("option", { value: optionValue, selected: String(optionValue) === String(selected) }, label)));
    select.addEventListener("change", () => onChange(select.value));
    return element("div", { class: "row" }, rowText(title, description), select);
}

function buttonRow({ title, description = "", label, disabled = false, onClick }) {
    return element("div", { class: "row" }, rowText(title, description),
        element("button", { class: "btn", disabled, onclick: onClick }, label));
}

function showAlert(text, kind = "danger") {
    $("#alert-text").textContent = text;
    $("#alert").className = `alert ${kind}`;
    $("#alert").hidden = false;
}

// A row with a text field, saved when changed
function textRow({ title, description = "", text, placeholder = "", list = null, onChange }) {
    const input = element("input", { class: "filter", type: "text", value: text, placeholder, list });
    input.addEventListener("change", () => onChange(input.value.trim()));
    return element("div", { class: "row" }, rowText(title, description), input);
}

// --- Waves: the weather -------------------------------------------------------------------------

// Towns found for the name typed, to pick from
let placeMatches = [];
// Whether PlankSecurity is signed in to Home Assistant, as Waves uses its sign-in
let homeAssistantSignedIn = false;

async function checkHomeAssistant() {
    try {
        await cockpit.spawn(["test", "-s", `${user.home}/.config/planksecurity/account.json`]);
        homeAssistantSignedIn = true;
    } catch {
        homeAssistantSignedIn = false;
    }
}

// Towns by that name, from Open-Meteo's place search
async function findPlaces(name) {
    const body = await cockpit.http({ address: "geocoding-api.open-meteo.com", port: 443, tls: {} })
        .get("/v1/search", { name, count: 8, language: (navigator.language || "en").split("-")[0], format: "json" });
    return (JSON.parse(body).results || []).map(r => ({
        name: r.name,
        detail: [...new Set([r.admin1, r.country].filter(Boolean))].join(", "),
        latitude: r.latitude,
        longitude: r.longitude,
    }));
}

async function choosePlace(place) {
    placeMatches = [];
    await saveMany("Weather", { Place: place.name, Latitude: place.latitude, Longitude: place.longitude });
    await render();
}

function wavesRows() {
    const weatherSource = value("Source", "openmeteo", "Weather") === "homeassistant" ? "homeassistant" : "openmeteo";
    const rows = [
        selectRow({ title: "Boxes", description: "Where the time, weather and media server boxes are on the screen",
                    options: [["bottom", "Along the bottom"], ["middle", "Across the middle"]],
                    selected: value("Boxes", "bottom", "Waves") === "middle" ? "middle" : "bottom", onChange: b => save("Boxes", b, "Waves") }),
        selectRow({ title: "Weather from", description: weatherSource === "openmeteo" ? "Free, with no account; it's told only where the town is"
                        : "A weather entity in Home Assistant, using PlankSecurity's sign-in",
                    options: [["openmeteo", "Open-Meteo"], ["homeassistant", "Home Assistant"]],
                    selected: weatherSource, onChange: async w => { await save("Source", w, "Weather"); await render(); } }),
    ];
    if (weatherSource === "openmeteo") {
        rows.push(textRow({ title: "Town", description: "Type your town or city and press Enter, then pick it if there are several",
                            text: value("Place", "", "Weather"), placeholder: "Town or city",
                            onChange: async name => {
                                if (name.length === 0) return;
                                try {
                                    const found = await findPlaces(name);
                                    if (found.length === 0) {
                                        showAlert(`No town called ${name}. Try another spelling.`, "warning");
                                    } else if (found.length === 1) {
                                        await choosePlace(found[0]);
                                    } else {
                                        placeMatches = found;
                                        await render();
                                    }
                                } catch (ex) {
                                    showAlert(`Couldn't look for the town: ${ex.message || ex}`);
                                }
                            } }));
        if (placeMatches.length > 0) {
            rows.push(selectRow({ title: "Which one?", options: [[-1, "Pick one…"]].concat(placeMatches.map((p, i) => [i, `${p.name}, ${p.detail}`])),
                                  selected: -1, onChange: i => { if (Number(i) >= 0) choosePlace(placeMatches[Number(i)]); } }));
        }
        rows.push(selectRow({ title: "Temperatures in", options: [["auto", "Automatic, from the region"], ["celsius", "Celsius"], ["fahrenheit", "Fahrenheit"]],
                              selected: value("Units", "auto", "Weather"), onChange: u => save("Units", u, "Weather") }));
    } else {
        rows.push(textRow({ title: "Weather entity",
                            description: homeAssistantSignedIn ? "Its entity ID in Home Assistant, such as weather.home"
                                : "Sign in to Home Assistant in PlankSecurity on the TV first; Waves uses that sign-in",
                            text: value("Entity", "", "Weather"), placeholder: "weather.home",
                            onChange: e => save("Entity", e, "Weather") }));
    }
    rows.push(element("div", { class: "row" }, rowText("Newest and last watched",
        "From your Jellyfin server, using Plank Stream's sign-in on the TV. Nothing is marked as played.")));
    return rows;
}

async function render() {
    const isRunning = await running();
    $("#status").replaceChildren(
        element("div", { class: "row" }, rowText(
            isRunning ? "PlankSaver is running" : "PlankSaver isn't running",
            isRunning ? "It comes on by itself after the chosen time with nothing pressed."
                : "It starts by itself in Plasma Bigscreen. Open PlankSaver from the TV's launcher to start it now.")),
        buttonRow({ title: "Show it now", description: "Shows the screen saver on the TV at once; any key on the remote takes it away",
                    label: "Show", disabled: !isRunning, onClick: showNow }));

    const source = number("Source", 1, 0, 4);
    const enabled = value("Enabled", "true") !== "false";
    const folder = value("Folder", "") || picturesFolder;
    const minutes = m => m === 1 ? "1 minute" : `${m} minutes`;
    const seconds = s => s >= 60 ? minutes(s / 60) : `${s} seconds`;
    const rerender = async (key, newValue) => { await save(key, newValue); await render(); };

    $("#settings").replaceChildren(...[
        switchRow({ title: "Screen saver", description: enabled ? "" : "Off: the screen stays as it is until Plasma turns it off",
                    checked: enabled, onChange: on => rerender("Enabled", on ? "true" : "false") }),
        selectRow({ title: "Starts after", description: "With nothing pressed on the remote, keyboard or mouse",
                    options: [...new Set([1, 5, 10, 15, 30, 60, number("Minutes", 10, 1, 240)])].sort((a, b) => a - b).map(m => [m, minutes(m)]),
                    selected: number("Minutes", 10, 1, 240), onChange: m => save("Minutes", m) }),
        selectRow({ title: "Shows", options: [[0, "A clock"], [1, "The picture of the day"], [2, "Pictures from a folder"], [3, "A fireplace"], [4, "Waves, with the time, weather and media server"]],
                    selected: source, onChange: s => rerender("Source", s) }),
        source === 1 ? selectRow({ title: "Picture of the day from",
                    description: pictureOfTheDay ? "Today's picture, with its title and who took it"
                        : "Needs Plasma's Picture of the Day wallpaper, in the kdeplasma6-addons package; until then, the clock shows",
                    options: [["bing", "Bing"], ["apod", "NASA Astronomy Picture of the Day"], ["wcpotd", "Wikimedia Commons"],
                              ["flickr", "Flickr"], ["simonstalenhag", "Simon Stålenhag"]],
                    selected: value("Provider", "bing"), onChange: p => save("Provider", p) }) : null,
        source === 2 ? textRow({ title: "Folder", description: "Its folders inside are included. Pick one from the list, or type a full path, such as a share mounted at /mnt/photos",
                    text: folder, placeholder: picturesFolder, list: "folders",
                    onChange: async path => {
                        if (path.length === 0) path = picturesFolder;
                        try {
                            await cockpit.spawn(["test", "-d", path]);
                        } catch {
                            showAlert(`There's no folder ${path} on this computer.`, "warning");
                            return;
                        }
                        await save("Folder", path);
                    } }) : null,
        source === 2 ? element("datalist", { id: "folders" }, folders.map(f => element("option", { value: f }))) : null,
        source === 2 ? selectRow({ title: "Each picture shows for", options: [10, 30, 60, 300].map(s => [s, seconds(s)]),
                    selected: number("PictureSeconds", 30, 5, 3600), onChange: s => save("PictureSeconds", s) }) : null,
        ...(source === 4 ? wavesRows() : []),
        source !== 0 && source !== 4 ? switchRow({ title: source === 3 ? "Clock by the fire" : "Clock on the pictures", description: "A small clock in the bottom right corner",
                    checked: value("ClockOnPictures", "true") !== "false", onChange: on => save("ClockOnPictures", on ? "true" : "false") }) : null,
    ].filter(Boolean));
}

async function load() {
    $("#loading").hidden = false;
    $("#content").hidden = true;
    try {
        user = await cockpit.user();
        $("#user").textContent = user.name;
        const runtime = `/run/user/${user.id}`;
        userEnviron = [`XDG_RUNTIME_DIR=${runtime}`, `DBUS_SESSION_BUS_ADDRESS=unix:path=${runtime}/bus`];
        if (settingsFile) settingsFile.close();
        settingsFile = cockpit.file(`${user.home}/.config/planksaverrc`);
        settings = parseIni(await settingsFile.read());
        await Promise.all([findFolders(), checkPictureOfTheDay(), checkHomeAssistant()]);
        await render();
        $("#content").hidden = false;
    } catch (ex) {
        showAlert(String(ex.message || ex.problem || ex));
    } finally {
        $("#loading").hidden = true;
    }
}

$("#reload").addEventListener("click", load);
$("#alert-close").addEventListener("click", () => { $("#alert").hidden = true; });
load();
