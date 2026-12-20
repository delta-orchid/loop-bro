autowatch = 1;
inlets = 1;
outlets = 3;

// Outlet 0: set <levelDb>      -> obj_dial_input (Input Lvl, -80.0..0.0 dB)
// Outlet 1: set <trigZoneIdx>  -> obj_menu_trig  (Trig Zone, 0..3)
// Outlet 2: set <relZoneIdx>   -> obj_menu_rel   (Rel Zone, 0..3)

var lastLevelDb = -80.0;
var startThreshDb = -30.0;
var stopThreshDb = -48.0;

var lastTrigZone = -1;
var lastRelZone = -1;

function clampDb(val) {
    var db = parseFloat(val);
    if (isNaN(db) || !isFinite(db)) {
        return -80.0;
    }
    if (db < -80.0) return -80.0;
    if (db > 0.0) return 0.0;
    return db;
}

function computeTrigZone(levelDb, threshDb) {
    var diff = levelDb - threshDb;
    if (diff >= 0.0) return 3; // |||| TRIG
    if (diff >= -3.0) return 2; // |||  CLOSE
    if (diff >= -6.0) return 1; // ||   NEAR
    return 0;                   // |    FAR
}

function computeRelZone(levelDb, threshDb) {
    var diff = levelDb - threshDb;
    if (diff > 6.0) return 0;   // |||| ABOVE
    if (diff > 3.0) return 1;   // |||  NEAR
    if (diff >= 0.0) return 2;  // ||   HOLD
    return 3;                   // |    STOP
}

function emitTrigZone() {
    var z = computeTrigZone(lastLevelDb, startThreshDb);
    if (z !== lastTrigZone) {
        lastTrigZone = z;
        outlet(1, "set", z);
    }
}

function emitRelZone() {
    var z = computeRelZone(lastLevelDb, stopThreshDb);
    if (z !== lastRelZone) {
        lastRelZone = z;
        outlet(2, "set", z);
    }
}

function meter(val) {
    lastLevelDb = clampDb(val);
    outlet(0, "set", lastLevelDb);
    emitTrigZone();
    emitRelZone();
}

function start_thresh(val) {
    startThreshDb = clampDb(val);
    emitTrigZone();
}

function stop_thresh(val) {
    stopThreshDb = clampDb(val);
    emitRelZone();
}
