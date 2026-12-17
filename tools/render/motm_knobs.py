# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/render/motm_knobs.py: the hand on the MOTM ACID sweep knob (the ENV -> LPG matrix amount, "env_lpg")
# for each reference excerpt, as render.c AUTO strings (seconds:amount). Derived from the reference's own peak cutoffs
# through our measured amount -> peak-cutoff calibration (notes/acid-tuning.md, "knob positions" and section 9):
#   dark: the cutoff at the end of each 1-step F#1 gate (~260 Hz early, ~70 Hz in the middle, ~200 Hz at the end),
#   open / tail: the median ON-step peak; the knob is held through each gate and moved in the last 30 ms before the
#   next ON step (a linear ramp across a held gate would add a rise the reference does not have).
# The sound's own GATE LEVEL (0.024) and DECAY (0.66) stay as they are.
EXC_ENV = {
    "dark": {"AUTO": "env_lpg:0.00:11.6,1.10:12.9,1.60:9.2,2.20:8.0,3.00:6.3,6.30:6.6,7.00:7.1,7.50:8.3,7.75:9.6,8.00:9.6"},
    "open": {"AUTO": (
        "env_lpg:0.303:45.0,0.586:45.0,0.616:39.0,1.055:39.0,1.085:33.0,1.681:33.0,1.711:28.7,1.994:28.7,2.024:30.7,2.463"
        ":30.7,2.493:30.7,2.776:30.7,2.806:33.8,3.089:33.8,3.119:35.2,3.558:35.2,3.588:36.0,4.184:36.0,4.214:47.0,4.497:4"
        "7.0,4.527:58.1,4.966:58.1,4.996:55.0,5.279:55.0,5.309:55.0,5.592:55.0,5.622:56.6,6.062:56.6,6.092:43.0,6.687:43."
        "0,6.717:32.2,7.000:32.2,7.030:26.7,7.470:26.7,7.500:40.0,7.783:40.0,7.813:46.0,8.095:46.0,8.125:58.1,8.565:58.1,"
        "8.595:60.4,9.191:60.4,9.221:37.0,9.503:37.0,9.533:35.2")},
    "tail": {"AUTO": (
        "env_lpg:0.114:30.0,0.554:30.0,0.584:24.7,1.179:24.7,1.209:34.5,1.492:34.5,1.522:40.0,1.962:40.0,1.992:23.3,2.275"
        ":23.3,2.305:20.5,2.587:20.5,2.617:14.0,3.057:14.0,3.087:21.5,3.683:21.5,3.713:26.7,3.995:26.7,4.025:26.7,4.465:2"
        "6.7,4.495:20.0,4.778:20.0,4.808:19.0,5.091:19.0,5.121:16.0,5.560:16.0,5.590:13.7,6.186:13.7,6.216:14.8,6.499:14."
        "8,6.529:14.8,6.968:14.8,6.998:11.2,7.281:11.2,7.311:10.0,7.594:10.0,7.624:10.0,8.063:10.0,8.093:13.7,8.689:13.7,"
        "8.719:18.5,9.002:18.5,9.032:18.0,9.471:18.0,9.501:22.7,9.784:22.7,9.814:26.7,10.097:26.7,10.127:31.5,10.566:31.5"
        ",10.596:31.5,11.192:31.5,11.222:58.1,11.505:58.1,11.535:57.3")},
}
