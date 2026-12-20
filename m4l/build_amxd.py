#!/usr/bin/env python3
"""
build_amxd.py - Generates LoopBroControl.amxd Max for Live device
"""

import os
import json
import struct
import shutil

def generate_amxd():
    patcher = {
        "patcher": {
            "fileversion": 1,
            "appversion": {
                "major": 8,
                "minor": 6,
                "revision": 0,
                "architecture": "x64",
                "modernui": 1
            },
            "classnamespace": "box",
            "rect": [80.0, 80.0, 1080.0, 750.0],
            "openrect": [0.0, 0.0, 885.0, 165.0],
            "bglocked": 0,
            "openinpresentation": 1,
            "default_fontsize": 11.0,
            "default_fontface": 0,
            "default_fontname": "Ableton Sans Medium Regular",
            "gridonopen": 1,
            "gridsize": [8.0, 8.0],
            "gridsnaponopen": 1,
            "objectsnaponopen": 1,
            "statusbarvisible": 2,
            "toolbarvisible": 1,
            "devicewidth": 885.0,
            "description": "Loop Bro M4L Controller & Auto Clip-Slot Inserter",
            "tags": "LoopBro,Looper,Guitar,Utility",
            "boxes": [],
            "lines": []
        }
    }

    boxes = patcher["patcher"]["boxes"]
    lines = patcher["patcher"]["lines"]

    def add_box(id_name, maxclass, text="", patching_rect=[0,0,100,20], presentation=0, pres_rect=[0,0,100,20], extra=None):
        box_dict = {
            "id": id_name,
            "maxclass": maxclass,
            "numinlets": 1,
            "numoutlets": 1,
            "patching_rect": patching_rect
        }
        if text:
            box_dict["text"] = text
        if presentation:
            box_dict["presentation"] = 1
            box_dict["presentation_rect"] = pres_rect
        if extra:
            box_dict.update(extra)
            if "annotation_name" in extra and "saved_attribute_attributes" in extra:
                val = extra["saved_attribute_attributes"].get("valueof", {})
                if "parameter_annotation_name" not in val:
                    val["parameter_annotation_name"] = extra["annotation_name"]
        boxes.append({"box": box_dict})
        return id_name

    def add_line(src_id, src_out, dst_id, dst_in):
        lines.append({
            "patchline": {
                "source": [src_id, src_out],
                "destination": [dst_id, dst_in]
            }
        })

    # ==========================================================
    # 1. Audio IO & Oscilloscope
    # ==========================================================
    add_box("obj_plugin", "newobj", "plugin~", [30.0, 30.0, 54.0, 22.0], extra={"numoutlets": 2, "outlettype": ["signal", "signal"]})
    add_box("obj_plugout", "newobj", "plugout~", [30.0, 100.0, 54.0, 22.0], extra={"numinlets": 2})

    # Pass audio through untouched
    add_line("obj_plugin", 0, "obj_plugout", 0)
    add_line("obj_plugin", 1, "obj_plugout", 1)

    # Live oscilloscope in presentation
    add_box("obj_scope", "live.scope~", "", [120.0, 100.0, 130.0, 60.0], presentation=1, pres_rect=[644.0, 30.0, 230.0, 120.0],
            extra={
                "numinlets": 2,
                "fgcolor": [0.04, 0.85, 1.0, 1.0],
                "bgcolor": [0.11, 0.12, 0.15, 1.0],
                "samples": 512,
                "annotation_name": "Track Audio Scope",
                "annotation": "Real-time oscilloscope displaying audio playing on the track."
            })
    add_line("obj_plugin", 0, "obj_scope", 0)
    add_line("obj_plugin", 1, "obj_scope", 1)

    # ==========================================================
    # 2. OSC Core (udpreceive 9002 & udpsend 127.0.0.1 9001)
    # ==========================================================
    add_box("obj_udprcv", "newobj", "udpreceive 9002", [300.0, 30.0, 105.0, 22.0], extra={"numoutlets": 1, "outlettype": [""]})
    add_box("obj_udpsnd", "newobj", "udpsend 127.0.0.1 9001", [680.0, 480.0, 135.0, 22.0])

    route_patterns = [
        "/loopbro/state",
        "/loopbro/playhead",
        "/loopbro/meter",
        "/loopbro/waveform/file",
        "/loopbro/param/startThresholdDb",
        "/loopbro/param/stopThresholdDb",
        "/loopbro/param/preRollMs",
        "/loopbro/param/stopHoldMs"
    ]
    route_cmd = "route " + " ".join(route_patterns)
    add_box("obj_route_osc", "newobj", route_cmd, [300.0, 70.0, 620.0, 22.0],
            extra={"numoutlets": len(route_patterns) + 1, "outlettype": [""] * (len(route_patterns) + 1)})
    add_line("obj_udprcv", 0, "obj_route_osc", 0)

    # ==========================================================
    # 3. Waveform Display & Auto Clip-Slot Insertion
    # ==========================================================
    add_box("obj_buffer", "newobj", "buffer~ loopbro_take 1000 2", [450.0, 260.0, 160.0, 22.0])
    add_box("obj_waveform", "waveform~", "", [450.0, 300.0, 200.0, 80.0], presentation=1, pres_rect=[374.0, 30.0, 260.0, 120.0],
            extra={
                "buffername": "loopbro_take",
                "bgcolor": [0.11, 0.12, 0.15, 1.0],
                "waveformcolor": [0.04, 0.65, 1.0, 0.85],
                "selectcolor": [0.15, 0.35, 0.6, 0.3],
                "cursorcolor": [1.0, 0.8, 0.1, 0.95],
                "setmode": 0,
                "quiet": 1,
                "annotation_name": "Last Captured Riff",
                "annotation": "Visual display of the most recently captured audio riff."
            })

    # Outlet 3: /loopbro/waveform/file -> replace buffer AND insert into next clip slot
    add_box("obj_prep_read", "newobj", "prepend replace", [450.0, 190.0, 95.0, 22.0])
    add_line("obj_route_osc", 3, "obj_prep_read", 0)
    add_line("obj_prep_read", 0, "obj_buffer", 0)

    add_box("obj_js_insert", "newobj", "js loopbro_insert_clip.js", [560.0, 190.0, 160.0, 22.0])
    add_line("obj_route_osc", 3, "obj_js_insert", 0)

    # Auto-toggle track Monitor state on /loopbro/state changes
    add_box("obj_prep_mon", "newobj", "prepend set_monitor", [560.0, 150.0, 130.0, 22.0])
    add_line("obj_prep_mon", 0, "obj_js_insert", 0)

    # ==========================================================
    # 4. State & Labels in Presentation
    # ==========================================================
    add_box("obj_lbl_title", "live.comment", "LOOP BRO CONTROL", [30.0, 300.0, 120.0, 18.0],
            presentation=1, pres_rect=[10.0, 10.0, 150.0, 18.0],
            extra={
                "fontname": "Ableton Sans Bold Regular", "fontsize": 11.0, "textcolor": [1.0, 1.0, 1.0, 0.95],
                "annotation_name": "Loop Bro Control",
                "annotation": "Companion Max for Live device for Loop Bro. Arms auto-capture and automatically inserts & launches recorded loops in the next empty clip slot on this track."
            })

    add_box("obj_lbl_wave", "live.comment", "LAST CAPTURED RIFF", [300.0, 240.0, 130.0, 18.0],
            presentation=1, pres_rect=[374.0, 10.0, 140.0, 18.0],
            extra={
                "fontname": "Ableton Sans Bold Regular", "fontsize": 10.0, "textcolor": [0.3, 0.7, 1.0, 0.9],
                "annotation_name": "Last Captured Riff",
                "annotation": "Visual display of the most recently captured audio riff."
            })

    add_box("obj_lbl_scope", "live.comment", "TRACK SCOPE", [520.0, 240.0, 120.0, 18.0],
            presentation=1, pres_rect=[644.0, 10.0, 130.0, 18.0],
            extra={
                "fontname": "Ableton Sans Bold Regular", "fontsize": 10.0, "textcolor": [0.04, 0.85, 1.0, 0.9],
                "annotation_name": "Track Audio Scope",
                "annotation": "Real-time oscilloscope displaying audio playing on the track."
            })

    add_box("obj_state_badge", "live.comment", "IDLE", [200.0, 190.0, 90.0, 18.0],
            presentation=1, pres_rect=[268.0, 10.0, 92.0, 18.0],
            extra={
                "fontname": "Ableton Sans Bold Regular", "fontsize": 10.0, "justification": 1, "textcolor": [1.0, 0.75, 0.1, 1.0],
                "annotation_name": "Loop Bro Engine State",
                "annotation": "Displays the current state of Loop Bro: IDLE, ARMED, RECORDING, or CAPTURED."
            })

    # Outlet 0: /loopbro/state [stateInt, stateStr]
    add_box("obj_unpack_state", "newobj", "unpack 0 s", [200.0, 110.0, 90.0, 22.0],
            extra={"numoutlets": 2, "outlettype": ["int", ""]})
    add_line("obj_route_osc", 0, "obj_unpack_state", 0)
    add_line("obj_unpack_state", 0, "obj_prep_mon", 0)

    add_box("obj_prep_set", "newobj", "prepend set", [250.0, 150.0, 80.0, 22.0])
    add_line("obj_unpack_state", 1, "obj_prep_set", 0)
    add_line("obj_prep_set", 0, "obj_state_badge", 0)

    # ==========================================================
    # 5. ARM Button (live.text mode=1)
    # ==========================================================
    add_box("obj_btn_arm", "live.text", "", [30.0, 340.0, 60.0, 20.0],
            presentation=1, pres_rect=[10.0, 32.0, 160.0, 24.0],
            extra={
                "text": "ARM", "texton": "DISARM", "mode": 1,
                "automation": "Disarmed", "automationon": "Armed",
                "bgoncolor": [1.0, 0.6, 0.0, 1.0],
                "activebgoncolor": [1.0, 0.6, 0.0, 1.0],
                "parameter_enable": 1,
                "varname": "Arm/Disarm",
                "annotation_name": "Arm / Disarm Recording",
                "annotation": "Arms Loop Bro for automatic threshold-based recording. Once finished, the loop is automatically appended to the next empty clip slot and launched.",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Arm",
                        "parameter_longname": "Arm/Disarm",
                        "parameter_type": 2,
                        "parameter_mmax": 1.0,
                        "parameter_enum": ["Disarmed", "Armed"],
                        "parameter_initial_enable": 1,
                        "parameter_initial": [0.0],
                        "parameter_linknames": 1
                    }
                }
            })
    add_box("obj_msg_arm", "newobj", "prepend /loopbro/arm", [30.0, 370.0, 130.0, 22.0])
    add_line("obj_btn_arm", 0, "obj_msg_arm", 0)
    add_line("obj_msg_arm", 0, "obj_udpsnd", 0)

    # State update router for ARM button:
    # 0 = Idle:      arm=0, texton="DISARM"
    # 1 = Armed:     arm=1, texton="DISARM"
    # 2 = Recording: arm=1, texton="STOP REC"
    # 3 = Captured:  arm=0 (AUTO-DISARM!), texton="DISARM"
    add_box("obj_sel_state", "newobj", "select 0 1 2 3", [200.0, 150.0, 110.0, 22.0],
            extra={"numoutlets": 5, "outlettype": ["bang","bang","bang","bang",""]})
    add_line("obj_unpack_state", 0, "obj_sel_state", 0)

    add_box("obj_arm0", "message", "set 0", [170.0, 230.0, 45.0, 22.0])
    add_box("obj_arm1", "message", "set 1", [220.0, 230.0, 45.0, 22.0])
    add_box("obj_txt_disarm", "message", "texton DISARM", [170.0, 255.0, 85.0, 22.0])
    add_box("obj_txt_stoprec", "message", "texton \"STOP REC\"", [220.0, 255.0, 105.0, 22.0])

    # State 0 (Idle)
    add_line("obj_sel_state", 0, "obj_arm0", 0)
    add_line("obj_sel_state", 0, "obj_txt_disarm", 0)

    # State 1 (Armed)
    add_line("obj_sel_state", 1, "obj_txt_disarm", 0)
    add_line("obj_sel_state", 1, "obj_arm1", 0)

    # State 2 (Recording)
    add_line("obj_sel_state", 2, "obj_txt_stoprec", 0)
    add_line("obj_sel_state", 2, "obj_arm1", 0)

    # State 3 (Captured -> Auto-disarms ARM button)
    add_line("obj_sel_state", 3, "obj_arm0", 0)
    add_line("obj_sel_state", 3, "obj_txt_disarm", 0)

    add_line("obj_arm0", 0, "obj_btn_arm", 0)
    add_line("obj_arm1", 0, "obj_btn_arm", 0)
    add_line("obj_txt_disarm", 0, "obj_btn_arm", 0)
    add_line("obj_txt_stoprec", 0, "obj_btn_arm", 0)

    # ==========================================================
    # 6. Input Meter, Threshold Zones & Detection Knobs
    # ==========================================================
    # Read-only Input Level (-80 to 0 dB)
    add_box("obj_dial_input", "live.dial", "", [760.0, 240.0, 44.0, 48.0],
            presentation=1, pres_rect=[18.0, 64.0, 48.0, 48.0],
            extra={
                "ignoreclick": 1,
                "parameter_enable": 1,
                "varname": "Input Level",
                "annotation_name": "Input Level",
                "annotation": "Read-only live input level in dB streamed from Loop Bro (/loopbro/meter).",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Input Lvl",
                        "parameter_longname": "Input Level",
                        "parameter_type": 0,
                        "parameter_mmin": -80.0,
                        "parameter_mmax": 0.0,
                        "parameter_initial_enable": 1,
                        "parameter_initial": -80.0,
                        "parameter_unitstyle": 4,
                        "parameter_linknames": 1
                    }
                }
            })

    # Read-only Trigger Zone (proximity to Start Threshold)
    add_box("obj_menu_trig", "live.menu", "", [820.0, 240.0, 86.0, 22.0],
            presentation=1, pres_rect=[178.0, 33.0, 86.0, 22.0],
            extra={
                "ignoreclick": 1,
                "parameter_enable": 1,
                "varname": "Trigger Zone",
                "annotation_name": "Trigger Zone",
                "annotation": "Read-only proximity to Start Threshold: FAR (<-6 dB), NEAR (-6..-3 dB), CLOSE (-3..0 dB), TRIG (>=0 dB).",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Trig Zone",
                        "parameter_longname": "Trigger Zone",
                        "parameter_type": 2,
                        "parameter_mmax": 3,
                        "parameter_enum": ["|", "||", "|||", "||||"],
                        "parameter_initial_enable": 1,
                        "parameter_initial": [0.0],
                        "parameter_linknames": 1
                    }
                }
            })

    # Read-only Release Zone (proximity to Stop Threshold)
    add_box("obj_menu_rel", "live.menu", "", [916.0, 240.0, 88.0, 22.0],
            presentation=1, pres_rect=[272.0, 33.0, 88.0, 22.0],
            extra={
                "ignoreclick": 1,
                "parameter_enable": 1,
                "varname": "Release Zone",
                "annotation_name": "Release Zone",
                "annotation": "Read-only proximity to Stop Threshold: ABOVE (>+6 dB), NEAR (+3..+6 dB), HOLD (0..+3 dB), STOP (<0 dB).",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Rel Zone",
                        "parameter_longname": "Release Zone",
                        "parameter_type": 2,
                        "parameter_mmax": 3,
                        "parameter_enum": ["||||", "|||", "||", "|"],
                        "parameter_initial_enable": 1,
                        "parameter_initial": [3.0],
                        "parameter_linknames": 1
                    }
                }
            })

    # JS helper for /loopbro/meter clamping and zone calculation
    add_box("obj_js_meter", "newobj", "js loopbro_meter.js", [760.0, 190.0, 150.0, 22.0],
            extra={"numoutlets": 3, "outlettype": ["", "", ""]})
    add_box("obj_prep_meter", "newobj", "prepend meter", [760.0, 150.0, 95.0, 22.0])
    add_box("obj_prep_start_z", "newobj", "prepend start_thresh", [860.0, 150.0, 120.0, 22.0])
    add_box("obj_prep_stop_z", "newobj", "prepend stop_thresh", [860.0, 120.0, 120.0, 22.0])

    add_line("obj_route_osc", 2, "obj_prep_meter", 0)
    add_line("obj_prep_meter", 0, "obj_js_meter", 0)
    add_line("obj_prep_start_z", 0, "obj_js_meter", 0)
    add_line("obj_prep_stop_z", 0, "obj_js_meter", 0)

    add_line("obj_js_meter", 0, "obj_dial_input", 0)
    add_line("obj_js_meter", 1, "obj_menu_trig", 0)
    add_line("obj_js_meter", 2, "obj_menu_rel", 0)

    # 1. Start Threshold (-80 to 0 dB, def -30)
    add_box("obj_dial_start", "live.dial", "", [30.0, 420.0, 44.0, 48.0],
            presentation=1, pres_rect=[86.0, 64.0, 48.0, 48.0],
            extra={
                "parameter_enable": 1,
                "varname": "Start Threshold",
                "annotation_name": "Start Threshold",
                "annotation": "Input audio level in dB required to trigger automatic recording when armed.",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Start Thr",
                        "parameter_longname": "Start Threshold",
                        "parameter_type": 0,
                        "parameter_mmin": -80.0,
                        "parameter_mmax": 0.0,
                        "parameter_initial_enable": 1,
                        "parameter_initial": -30.0,
                        "parameter_unitstyle": 4,
                        "parameter_linknames": 1
                    }
                }
            })
    add_box("obj_msg_param_start", "newobj", "prepend /loopbro/param/startThresholdDb", [30.0, 480.0, 205.0, 22.0])
    add_line("obj_dial_start", 0, "obj_msg_param_start", 0)
    add_line("obj_msg_param_start", 0, "obj_udpsnd", 0)

    add_box("obj_set_start", "newobj", "prepend set", [600.0, 110.0, 75.0, 22.0])
    add_line("obj_route_osc", 4, "obj_set_start", 0)
    add_line("obj_set_start", 0, "obj_dial_start", 0)
    add_line("obj_dial_start", 0, "obj_prep_start_z", 0)
    add_line("obj_route_osc", 4, "obj_prep_start_z", 0)

    # 2. Stop Threshold (-80 to 0 dB, def -48)
    add_box("obj_dial_stop", "live.dial", "", [80.0, 420.0, 44.0, 48.0],
            presentation=1, pres_rect=[154.0, 64.0, 48.0, 48.0],
            extra={
                "parameter_enable": 1,
                "varname": "Stop Threshold",
                "annotation_name": "Stop Threshold",
                "annotation": "Input drop-off level in dB that signals the end of your phrase.",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Stop Thr",
                        "parameter_longname": "Stop Threshold",
                        "parameter_type": 0,
                        "parameter_mmin": -80.0,
                        "parameter_mmax": 0.0,
                        "parameter_initial_enable": 1,
                        "parameter_initial": -48.0,
                        "parameter_unitstyle": 4,
                        "parameter_linknames": 1
                    }
                }
            })
    add_box("obj_msg_param_stop", "newobj", "prepend /loopbro/param/stopThresholdDb", [80.0, 510.0, 205.0, 22.0])
    add_line("obj_dial_stop", 0, "obj_msg_param_stop", 0)
    add_line("obj_msg_param_stop", 0, "obj_udpsnd", 0)

    add_box("obj_set_stop", "newobj", "prepend set", [650.0, 110.0, 75.0, 22.0])
    add_line("obj_route_osc", 5, "obj_set_stop", 0)
    add_line("obj_set_stop", 0, "obj_dial_stop", 0)
    add_line("obj_dial_stop", 0, "obj_prep_stop_z", 0)
    add_line("obj_route_osc", 5, "obj_prep_stop_z", 0)

    # 3. Pre-Roll (0 to 2000 ms, def 50)
    add_box("obj_dial_preroll", "live.dial", "", [130.0, 420.0, 44.0, 48.0],
            presentation=1, pres_rect=[222.0, 64.0, 48.0, 48.0],
            extra={
                "parameter_enable": 1,
                "varname": "Pre-Roll Time",
                "annotation_name": "Pre-Roll Buffer Time",
                "annotation": "Amount of buffered audio (in ms) prepended prior to crossing Start Threshold.",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Pre-Roll",
                        "parameter_longname": "Pre-Roll Time",
                        "parameter_type": 0,
                        "parameter_mmin": 0.0,
                        "parameter_mmax": 2000.0,
                        "parameter_initial_enable": 1,
                        "parameter_initial": 50.0,
                        "parameter_unitstyle": 2,
                        "parameter_linknames": 1
                    }
                }
            })
    add_box("obj_msg_param_preroll", "newobj", "prepend /loopbro/param/preRollMs", [130.0, 540.0, 185.0, 22.0])
    add_line("obj_dial_preroll", 0, "obj_msg_param_preroll", 0)
    add_line("obj_msg_param_preroll", 0, "obj_udpsnd", 0)

    add_box("obj_set_preroll", "newobj", "prepend set", [700.0, 110.0, 75.0, 22.0])
    add_line("obj_route_osc", 6, "obj_set_preroll", 0)
    add_line("obj_set_preroll", 0, "obj_dial_preroll", 0)

    # 4. Stop Hold (50 to 10000 ms, def 500)
    add_box("obj_dial_stophold", "live.dial", "", [180.0, 420.0, 44.0, 48.0],
            presentation=1, pres_rect=[290.0, 64.0, 48.0, 48.0],
            extra={
                "parameter_enable": 1,
                "varname": "Stop Hold Time",
                "annotation_name": "Stop Hold Duration",
                "annotation": "Duration (in ms) signal must stay below Stop Threshold before finalizing recording.",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Stop Hold",
                        "parameter_longname": "Stop Hold Time",
                        "parameter_type": 0,
                        "parameter_mmin": 50.0,
                        "parameter_mmax": 10000.0,
                        "parameter_initial_enable": 1,
                        "parameter_initial": 500.0,
                        "parameter_unitstyle": 2,
                        "parameter_linknames": 1
                    }
                }
            })
    add_box("obj_msg_param_stophold", "newobj", "prepend /loopbro/param/stopHoldMs", [180.0, 570.0, 190.0, 22.0])
    add_line("obj_dial_stophold", 0, "obj_msg_param_stophold", 0)
    add_line("obj_msg_param_stophold", 0, "obj_udpsnd", 0)

    add_box("obj_set_stophold", "newobj", "prepend set", [750.0, 110.0, 75.0, 22.0])
    add_line("obj_route_osc", 7, "obj_set_stophold", 0)
    add_line("obj_set_stophold", 0, "obj_dial_stophold", 0)

    # Push 3 Parameter Banks Object
    add_box("obj_live_banks", "newobj", "live.banks", [380.0, 640.0, 65.0, 22.0],
            extra={"numoutlets": 1, "outlettype": [""]})

    # Sync Button & Loadbang
    add_box("obj_btn_sync", "live.text", "", [120.0, 640.0, 60.0, 20.0],
            presentation=1, pres_rect=[10.0, 124.0, 60.0, 22.0],
            extra={
                "text": "SYNC",
                "mode": 0,
                "annotation_name": "Sync with Loop Bro",
                "annotation": "Sends /loopbro/query to synchronize parameters and state with Loop Bro."
            })
    add_box("obj_loadbang", "newobj", "loadbang", [200.0, 640.0, 60.0, 22.0])
    add_box("obj_msg_query", "message", "/loopbro/query", [120.0, 670.0, 95.0, 22.0])

    add_line("obj_btn_sync", 0, "obj_msg_query", 0)
    add_line("obj_loadbang", 0, "obj_msg_query", 0)
    add_line("obj_msg_query", 0, "obj_udpsnd", 0)

    # Warp Mode selector (live.menu) - applies to newly inserted clips only
    add_box("obj_menu_warp", "live.menu", "", [280.0, 640.0, 96.0, 20.0],
            presentation=1, pres_rect=[78.0, 124.0, 140.0, 22.0],
            extra={
                "parameter_enable": 1,
                "varname": "Warp Mode",
                "annotation_name": "Warp Mode",
                "annotation": "Sets the Ableton Live warp mode applied to newly captured clips (existing clips are unchanged).",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Warp Mode",
                        "parameter_longname": "Warp Mode",
                        "parameter_type": 2,
                        "parameter_mmax": 5,
                        "parameter_enum": ["Beats", "Tones", "Texture", "Re-Pitch", "Complex", "Complex Pro"],
                        "parameter_initial_enable": 1,
                        "parameter_initial": [5.0],
                        "parameter_linknames": 1
                    }
                }
            })
    add_box("obj_msg_warp", "newobj", "prepend set_warp_mode", [280.0, 670.0, 145.0, 22.0])
    add_line("obj_menu_warp", 0, "obj_msg_warp", 0)
    add_line("obj_msg_warp", 0, "obj_js_insert", 0)

    # Auto BPM toggle (live.text mode=1, default ON)
    add_box("obj_btn_autobpm", "live.text", "", [440.0, 640.0, 86.0, 20.0],
            presentation=1, pres_rect=[226.0, 124.0, 134.0, 22.0],
            extra={
                "text": "BPM OFF", "texton": "AUTO BPM", "mode": 1,
                "automation": "Off", "automationon": "On",
                "bgoncolor": [0.2, 0.72, 0.45, 1.0],
                "activebgoncolor": [0.2, 0.72, 0.45, 1.0],
                "parameter_enable": 1,
                "varname": "Auto BPM",
                "annotation_name": "Auto BPM",
                "annotation": "When On, automatically updates Ableton Live's tempo to match each newly captured clip's auto-warped BPM.",
                "saved_attribute_attributes": {
                    "valueof": {
                        "parameter_shortname": "Auto BPM",
                        "parameter_longname": "Auto BPM",
                        "parameter_type": 2,
                        "parameter_mmax": 1.0,
                        "parameter_enum": ["Off", "On"],
                        "parameter_initial_enable": 1,
                        "parameter_initial": [1.0],
                        "parameter_linknames": 1
                    }
                }
            })
    add_box("obj_msg_autobpm", "newobj", "prepend set_auto_bpm", [440.0, 670.0, 135.0, 22.0])
    add_line("obj_btn_autobpm", 0, "obj_msg_autobpm", 0)
    add_line("obj_msg_autobpm", 0, "obj_js_insert", 0)

    # Sync initial menu/toggle values into JS on load
    add_line("obj_loadbang", 0, "obj_menu_warp", 0)
    add_line("obj_loadbang", 0, "obj_btn_autobpm", 0)

    patcher["patcher"]["parameters"] = {
        "obj_btn_arm": ["Arm/Disarm", "Arm", 0],
        "obj_dial_input": ["Input Level", "Input Lvl", 0],
        "obj_menu_trig": ["Trigger Zone", "Trig Zone", 0],
        "obj_dial_start": ["Start Threshold", "Start Thr", 0],
        "obj_menu_rel": ["Release Zone", "Rel Zone", 0],
        "obj_dial_stop": ["Stop Threshold", "Stop Thr", 0],
        "obj_dial_preroll": ["Pre-Roll Time", "Pre-Roll", 0],
        "obj_dial_stophold": ["Stop Hold Time", "Stop Hold", 0],
        "obj_menu_warp": ["Warp Mode", "Warp Mode", 0],
        "obj_btn_autobpm": ["Auto BPM", "Auto BPM", 0],
        "parameterbanks": {
            "0": {
                "index": 0,
                "name": "Main",
                "parameters": [
                    "Arm/Disarm",
                    "Input Level",
                    "Trigger Zone",
                    "Start Threshold",
                    "Release Zone",
                    "Stop Threshold",
                    "Pre-Roll Time",
                    "Stop Hold Time"
                ]
            },
            "1": {
                "index": 1,
                "name": "Clip",
                "parameters": [
                    "Warp Mode",
                    "Auto BPM",
                    "-",
                    "-",
                    "-",
                    "-",
                    "-",
                    "-"
                ]
            }
        },
        "inherited_shortname": 1
    }

    return patcher

def save_amxd(patcher, output_path):
    json_str = json.dumps(patcher, indent=4)
    json_bytes = json_str.encode('utf-8')

    # AMXD standard header (32 bytes)
    header = b'ampf\x04\x00\x00\x00aaaameta\x04\x00\x00\x00\x00\x00\x00\x00ptch' + struct.pack('<I', len(json_bytes))
    full_data = header + json_bytes

    os.makedirs(os.path.dirname(os.path.abspath(output_path)), exist_ok=True)
    with open(output_path, 'wb') as f:
        f.write(full_data)
    print(f"Successfully generated AMXD device: {output_path} ({len(full_data)} bytes)")

if __name__ == "__main__":
    repo_dir = "/Users/leonid/src/loop-bro/m4l"
    repo_amxd = os.path.join(repo_dir, "LoopBroControl.amxd")
    repo_js = os.path.join(repo_dir, "loopbro_insert_clip.js")
    repo_meter_js = os.path.join(repo_dir, "loopbro_meter.js")

    ableton_user_lib_dir = "/Users/leonid/Music/Ableton/User Library/Presets/Audio Effects/Max Audio Effect"
    ableton_amxd = os.path.join(ableton_user_lib_dir, "LoopBroControl.amxd")
    ableton_js = os.path.join(ableton_user_lib_dir, "loopbro_insert_clip.js")
    ableton_meter_js = os.path.join(ableton_user_lib_dir, "loopbro_meter.js")

    p = generate_amxd()
    save_amxd(p, repo_amxd)

    if os.path.isdir(ableton_user_lib_dir):
        shutil.copy2(repo_amxd, ableton_amxd)
        print(f"Installed to Ableton User Library: {ableton_amxd}")
        if os.path.isfile(repo_js):
            shutil.copy2(repo_js, ableton_js)
            print(f"Installed JS helper to Ableton User Library: {ableton_js}")
        if os.path.isfile(repo_meter_js):
            shutil.copy2(repo_meter_js, ableton_meter_js)
            print(f"Installed JS helper to Ableton User Library: {ableton_meter_js}")
    else:
        print(f"Ableton User Library directory not found: {ableton_user_lib_dir}")
