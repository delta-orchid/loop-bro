autowatch = 1;
inlets = 1;
outlets = 1;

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

function insertClip(filepath) {
    if (!filepath || filepath.length === 0) {
        return;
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

        var clip = new LiveAPI("this_device canonical_parent clip_slots " + targetIdx + " clip");
        if (clip && clip.id != 0) {
            // Reset any Auto-Warp tempo guessing so the clip plays at exact 1:1 original speed
            clip.set("warping", 0);
            clip.set("warping", 1);
            // Switch from Beats (0) to Complex Pro (6) so guitar sounds natural
            clip.set("warp_mode", 6);
            clip.set("looping", 1);
        }

        targetSlot.call("fire");
        post("LoopBro: Inserted & launched clip in slot " + (targetIdx + 1) + ": " + filepath + "\n");
        outlet(0, targetIdx + 1);
    } catch (e) {
        post("LoopBro: Error inserting clip: " + e + "\n");
    }
}
