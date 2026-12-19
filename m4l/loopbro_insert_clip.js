autowatch = 1;
inlets = 1;
outlets = 1;

// Live API warp_mode values:
// 0=Beats, 1=Tones, 2=Texture, 3=Re-Pitch, 4=Complex, (5=unused), 6=Complex Pro
var WARP_MODE_MAP = [0, 1, 2, 3, 4, 6];
var targetWarpModeIndex = 5; // Default: Complex Pro
var autoBpmEnabled = 1;      // Default: On

var pendingTask = null;
var pendingClipPath = "";
var pendingSlotPath = "";
var pendingSlotIdx = -1;
var pendingRetries = 0;

function anything() {
    var filepath = messagename;
    if (arguments.length > 0) {
        filepath = messagename + " " + arrayfromargs(arguments).join(" ");
    }
    insertClip(filepath);
}

function insert_clip(filepath) {
    insertClip(filepath);
}

function set_warp_mode(menuIndex) {
    var idx = parseInt(menuIndex, 10);
    if (isNaN(idx) || idx < 0 || idx >= WARP_MODE_MAP.length) {
        return;
    }
    targetWarpModeIndex = idx;
    post("LoopBro: Target warp mode set to index " + idx + " (Live warp_mode=" + WARP_MODE_MAP[idx] + ")\n");
}

function set_auto_bpm(enabled) {
    autoBpmEnabled = (parseFloat(enabled) > 0.5) ? 1 : 0;
    post("LoopBro: Auto BPM " + (autoBpmEnabled ? "ON" : "OFF") + "\n");
}

// stateInt: 0=Idle, 1=Armed, 2=Recording, 3=Captured, 4=Playing
// Ableton current_monitoring_state: 0=In, 1=Auto, 2=Off
function set_monitor(stateInt) {
    try {
        var track = new LiveAPI("this_device canonical_parent");
        if (!track || track.id == 0) {
            return;
        }
        if (stateInt === 1 || stateInt === 2) {
            // Armed or Recording -> switch Monitor to In so Loop Bro hears live input
            track.set("current_monitoring_state", 0);
        } else {
            // Idle / Captured -> switch Monitor back to Off so track clips play
            track.set("current_monitoring_state", 2);
        }
    } catch (e) {
        post("LoopBro: Error toggling monitor state: " + e + "\n");
    }
}

function getSelectedWarpMode() {
    return WARP_MODE_MAP[targetWarpModeIndex];
}

function isValidBpm(bpm) {
    return (typeof bpm === "number" && !isNaN(bpm) && isFinite(bpm) && bpm >= 20.0 && bpm <= 999.0);
}

function detectClipBpm(clip) {
    if (!clip || clip.id == 0) {
        return null;
    }

    // 1. Prefer warp_markers JSON (Live 11/12) for exact auto-warped sample-to-beat slope
    try {
        var rawMarkers = clip.get("warp_markers");
        if (rawMarkers && rawMarkers.length > 0) {
            var parsed = (typeof rawMarkers[0] === "string") ? JSON.parse(rawMarkers[0]) : rawMarkers[0];
            var markers = (parsed && parsed.warp_markers) ? parsed.warp_markers : null;
            if (markers && markers.length >= 2) {
                var first = markers[0];
                var last = markers[markers.length - 1];
                var dBeat = parseFloat(last.beat_time) - parseFloat(first.beat_time);
                var dSec = parseFloat(last.sample_time) - parseFloat(first.sample_time);
                if (dBeat > 0.0001 && dSec > 0.0001) {
                    var bpm = (60.0 * dBeat) / dSec;
                    if (isValidBpm(bpm)) {
                        return Math.round(bpm * 100.0) / 100.0;
                    }
                }
            }
        }
    } catch (e) {
        // Fall through to beat_to_sample_time
    }

    // 2. Fallback: clip.call("beat_to_sample_time", ...) across start_marker -> end_marker
    try {
        var startMarker = parseFloat(clip.get("start_marker"));
        var endMarker = parseFloat(clip.get("end_marker"));
        var dBeatFallback = endMarker - startMarker;
        if (dBeatFallback > 0.0001) {
            var t0 = parseFloat(clip.call("beat_to_sample_time", startMarker));
            var t1 = parseFloat(clip.call("beat_to_sample_time", endMarker));
            var dSecFallback = t1 - t0;
            if (dSecFallback > 0.0001) {
                var bpmFallback = (60.0 * dBeatFallback) / dSecFallback;
                if (isValidBpm(bpmFallback)) {
                    return Math.round(bpmFallback * 100.0) / 100.0;
                }
            }
        }
    } catch (e2) {
        // Ignore and return null
    }

    return null;
}

function finalizeInsertedClip(clip, slot, slotIdx, detectedBpm) {
    if (autoBpmEnabled && isValidBpm(detectedBpm)) {
        try {
            var song = new LiveAPI("live_set");
            if (song && song.id != 0) {
                song.set("tempo", detectedBpm);
                post("LoopBro: Set Live tempo to " + detectedBpm + " BPM (from clip auto-warp)\n");
            }
        } catch (e) {
            post("LoopBro: Error setting Live tempo: " + e + "\n");
        }
        clip.set("warping", 1);
    } else {
        // Reset any Auto-Warp tempo guessing so the clip plays at exact 1:1 original speed
        clip.set("warping", 0);
        clip.set("warping", 1);
    }

    clip.set("warp_mode", getSelectedWarpMode());
    clip.set("looping", 1);

    if (slot && slot.id != 0) {
        slot.call("fire");
    }
    outlet(0, slotIdx + 1);
}

function pollAutoWarpAndFinalize() {
    var clip = new LiveAPI(pendingClipPath);
    var slot = new LiveAPI(pendingSlotPath);
    if (!clip || clip.id == 0) {
        pendingTask = null;
        return;
    }

    var warping = parseInt(clip.get("warping"), 10);
    var detectedBpm = (warping === 1) ? detectClipBpm(clip) : null;

    if (!isValidBpm(detectedBpm) && pendingRetries < 8) {
        pendingRetries++;
        pendingTask.schedule(50);
        return;
    }

    pendingTask = null;
    finalizeInsertedClip(clip, slot, pendingSlotIdx, detectedBpm);
}

function insertClip(filepath) {
    if (!filepath || filepath.length === 0) {
        return;
    }

    if (pendingTask) {
        pendingTask.cancel();
        pendingTask = null;
    }

    try {
        var track = new LiveAPI("this_device canonical_parent");
        if (!track || track.id == 0) {
            post("LoopBro: Could not resolve parent track.\n");
            return;
        }

        // Ensure Monitor is Off so the newly inserted clip plays immediately
        track.set("current_monitoring_state", 2);

        var numSlots = track.getcount("clip_slots");
        var targetSlot = null;
        var targetIdx = -1;

        for (var i = 0; i < numSlots; i++) {
            var slot = new LiveAPI("this_device canonical_parent clip_slots " + i);
            if (slot && parseInt(slot.get("has_clip"), 10) === 0) {
                targetSlot = slot;
                targetIdx = i;
                break;
            }
        }

        // If all existing clip slots are occupied, append a new scene
        if (!targetSlot) {
            var song = new LiveAPI("live_set");
            song.call("create_scene", -1);
            targetIdx = numSlots;
            targetSlot = new LiveAPI("this_device canonical_parent clip_slots " + targetIdx);
        }

        if (!targetSlot || targetSlot.id == 0) {
            post("LoopBro: Failed to acquire empty clip slot.\n");
            return;
        }

        targetSlot.call("create_audio_clip", filepath);

        var slotPath = "this_device canonical_parent clip_slots " + targetIdx;
        var clipPath = slotPath + " clip";
        var clip = new LiveAPI(clipPath);
        if (!clip || clip.id == 0) {
            post("LoopBro: Clip creation did not return a valid clip.\n");
            return;
        }

        post("LoopBro: Inserted clip in slot " + (targetIdx + 1) + ": " + filepath + "\n");

        if (autoBpmEnabled) {
            // Preserve Live's auto-warp analysis so we can read the detected BPM
            clip.set("warping", 1);
            var immediateBpm = detectClipBpm(clip);
            if (isValidBpm(immediateBpm)) {
                finalizeInsertedClip(clip, targetSlot, targetIdx, immediateBpm);
            } else {
                pendingClipPath = clipPath;
                pendingSlotPath = slotPath;
                pendingSlotIdx = targetIdx;
                pendingRetries = 0;
                pendingTask = new Task(pollAutoWarpAndFinalize, this);
                pendingTask.schedule(50);
            }
        } else {
            finalizeInsertedClip(clip, targetSlot, targetIdx, null);
        }
    } catch (e) {
        post("LoopBro: Error inserting clip: " + e + "\n");
    }
}
