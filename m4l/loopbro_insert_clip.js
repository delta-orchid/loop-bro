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
            clip.set("looping", 1);
        }

        targetSlot.call("fire");
        post("LoopBro: Inserted & launched clip in slot " + (targetIdx + 1) + ": " + filepath + "\n");
        outlet(0, targetIdx + 1);
    } catch (e) {
        post("LoopBro: Error inserting clip: " + e + "\n");
    }
}
