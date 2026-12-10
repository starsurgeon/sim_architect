.pragma library

var background = "#0c1422"
var panel = "#131f30"
var raised = "#19283c"
var line = "#293a50"
var text = "#eef3fa"
var muted = "#a0afc2"
var accent = "#72b7ff"
var live = "#55d8b0"
var stale = "#f4c278"

function field(fields, key) { return fields && fields[key] ? fields[key] : ({}); }
function available(item) { return item && item.value !== undefined && item.value !== null; }
function format(item, decimals) {
    if (!available(item)) return "—";
    if (item.type === "geo_position")
        return Number(item.value.latitudeDeg).toLocaleString(Qt.locale("de_DE"), "f", 4)
            + " / " + Number(item.value.longitudeDeg).toLocaleString(Qt.locale("de_DE"), "f", 4);
    if (item.type === "real")
        return Number(item.value).toLocaleString(Qt.locale("de_DE"), "f", decimals);
    if (typeof item.value === "boolean") return item.value ? "Ein" : "Aus";
    // int64 wird absichtlich als Text erhalten; keine JS-Rundung über 2^53.
    return String(item.value);
}
function color(state) { return state === "available" ? live : state === "stale" ? stale : muted; }
function stateText(state) { return state === "available" ? "Beobachtet" : state === "stale" ? "Veraltet" : "Keine Beobachtung"; }
function name(key) {
    var labels = { altitude_msl_m: "Höhe über MSL", course_over_ground_deg: "Kurs über Grund",
                   ground_speed_mps: "Geschwindigkeit über Grund", position_wgs84: "Position WGS84" };
    return labels[key] || key;
}
function unit(key, item) {
    if (key === "altitude_msl_m") return "m MSL";
    if (key === "course_over_ground_deg" || key === "position_wgs84") return "°";
    if (key === "ground_speed_mps") return "m/s";
    return item && item.unit ? item.unit : "";
}
