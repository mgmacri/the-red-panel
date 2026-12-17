# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/render/motm_knobs.py: the hand on the MOTM ACID sweep knob (the ENV -> LPG matrix amount, "env_lpg")
# for each reference excerpt, as render.c AUTO strings (seconds:amount). Derived by `motm.py` from the reference's own
# per-step peak cutoffs (ON steps of ref-open / ref-tail) through our measured amount -> peak-cutoff calibration
# (notes/acid-tuning.md, "knob positions"); dark is a slow closing ramp. GATE LEVEL stays 0 (the sound's own).
EXC_ENV = {
    "dark": {"AUTO": "env_lpg:0:14,8:8"},          # the hand closing slowly, as the reference gets darker
    "open": {"AUTO": (
        "env_lpg:0.303:48.0,0.616:41.1,1.085:35.2,1.711:30.7,2.024:33.0,2.493:33.0,2.806:36.0,3.119:37.7,3.588:38.6,"
        "4.214:51.5,4.527:59.3,4.996:55.0,5.309:55.0,5.622:57.1,6.092:45.6,6.717:34.5,7.030:28.7,7.500:42.0,7.813:49.8,"
        "8.125:59.3,8.595:62.5,9.221:39.4,9.533:37.7")},
    "tail": {"AUTO": (
        "env_lpg:0.114:32.2,0.584:26.9,1.209:36.9,1.522:42.0,1.992:25.6,2.305:22.8,2.617:15.6,3.087:23.9,3.713:28.7,"
        "4.025:28.7,4.495:22.2,4.808:21.1,5.121:17.8,5.590:15.2,6.216:16.4,6.529:16.4,6.998:12.0,7.311:12.0,7.624:12.0,"
        "8.093:15.2,8.719:20.6,9.032:20.0,9.501:25.0,9.814:28.7,10.127:33.8,10.596:33.8,11.222:59.3,11.535:58.2")},
}
