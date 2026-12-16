# UI-SEQ: writes tests/scripts/uiseq-tour.json (the wasmtest tour of the SEQ and MATRIX pages).
#   python3 tests/stubs_uiseq/gen_tour.py tests/scripts/uiseq-tour.json
import json,sys
F1,F2,F3,F4,F5,F6,SHIFT,OCTD,OCTU,ENTER,K1,K2,K3,K4,K5,K6,RET,HOME,LEFT,MENU,RIGHT,REC,STOP,PLAY,DPUSH=range(25)
E1,E2,E3,E4,EA,EB,ED=range(7)
steps=[];t=[0.2]
def w(d=0.15): t[0]=round(t[0]+d,3)
def ev(*a): steps.append({"t":t[0],"ev":list(a)})
def btn(b,hold=0.08): ev(3,b,1,0); w(hold); ev(3,b,0,0); w()
def down(b): ev(3,b,1,0); w(0.08)
def up(b): ev(3,b,0,0); w(0.08)
def pad(p,hold=0.08): ev(1,p,1,0.8); w(hold); ev(1,p,0,0); w()
def pdown(p): ev(1,p,1,0.8); w(0.1)
def pup(p): ev(1,p,0,0); w(0.1)
def enc(e,v):
    n=abs(v)
    for i in range(int(n)): ev(4,e,0,1 if v>0 else -1); w(0.02)
    w(0.1)
def touch(x,y): ev(16,0,1,y*512+x); w(0.05); ev(16,2,0,y*512+x); w()
def note(n): ev(9,n,1,0.9); w(0.1); ev(9,n,0,0); w()
def shot(n): w(0.1); steps.append({"t":t[0],"shot":n}); w(0.1)
def tap_shift(): ev(3,SHIFT,1,0); w(0.08); ev(3,SHIFT,0,0); w(0.4)   # a tap (nothing between): SHIFT latches / unlatches (R04)
def hold(b,sec=0.75): ev(3,b,1,0); w(sec); ev(3,b,0,0); w()      # DATA push held 0.6 s: FOCUS on / off (R03)
# ---- SEQ / GRID
btn(K6); shot("01-seq-grid")
pad(1); pad(5); touch(30+13*18+9+8, 77+10)          # two trigs by pad, one by touch (step 14)
pdown(2); enc(E1,25); enc(E4,-12); shot("02-seq-grid-hold-lock"); pup(2)     # hold pad 3, lock FOLD + DECAY
pdown(9); note(67); pup(9)                           # hold pad 10 + a key = its note
enc(EA,6); btn(DPUSH); enc(EB,5)                     # without pads: A cursor, DATA push, B note
btn(F1); enc(E2,18); shot("03-seq-grid-latched"); btn(F5); shot("03b-seq-grid-nolock-sure"); btn(F5); btn(F1)   # F1 LOCK, lock CENTER, NO LOCK twice, release
btn(F5); shot("03c-seq-grid-clear-sure"); btn(F5); shot("03d-seq-grid-cleared-undo"); btn(F5); shot("03e-seq-grid-undone")   # R05
tap_shift(); shot("03f-seq-grid-shift-latched"); tap_shift(); shot("03g-seq-grid-shift-off")                             # R04
hold(DPUSH); enc(ED,3); shot("03h-seq-grid-focus"); btn(RET)                                                            # R03
btn(PLAY); w(1.3); shot("04-seq-grid-playing")
down(F2); w(0.3); shot("05-seq-grid-fill"); up(F2)
btn(F6); shot("06-seq-grid-track2"); down(SHIFT); btn(F6); up(SHIFT)
# ---- STEP
btn(RIGHT); enc(EA,-4); shot("07-seq-step")
enc(E1,3); enc(E2,-20); enc(E3,6); enc(E4,-5)
btn(F5); enc(E1,7); enc(E2,3); enc(E3,1); enc(E4,1); shot("08-seq-step-row2")   # F5 = ROW 1/2
btn(F4); shot("09-seq-step-locktrig"); btn(F4); btn(F4); btn(F5)
pdown(2); shot("10-seq-step-held-locks"); enc(E1,2); pup(2)
# ---- PATTERN
btn(RIGHT); shot("11-seq-pattern")
btn(STOP); btn(PLAY); w(0.3); pad(2); w(0.3); shot("12-seq-pattern-cued")
btn(F3); pad(1); down(SHIFT); pad(4); up(SHIFT); shot("13-seq-pattern-mutes"); down(SHIFT); pad(4); up(SHIFT); pad(1); btn(F3)
btn(F6); enc(E1,-8); enc(E2,1); enc(E3,8); shot("14-seq-pattern-pertrack"); btn(F6)
btn(F1); shot("15-seq-pattern-bankB"); down(SHIFT); btn(F1); up(SHIFT)
# ---- SONG
btn(RIGHT); shot("16-seq-song-empty")
btn(F3); enc(E2,3)
btn(F3); enc(E1,2); enc(E2,1); pad(2); pad(5)
btn(F3); enc(E1,16); enc(E2,7); enc(E3,-1)
btn(F3); btn(F5)
btn(F3); enc(E1,4)
enc(ED,-3); shot("17-seq-song")
btn(F6); w(0.6); shot("18-seq-song-go")
enc(ED,4); btn(F4); shot("18b-seq-song-delete-sure"); btn(F4); shot("18c-seq-song-deleted-undo"); btn(F2); shot("19-seq-song-loop"); btn(F1)
btn(LEFT); btn(F2); pad(0); btn(F2); btn(RIGHT)
btn(HOME); shot("20-seq-help"); btn(HOME)
btn(LEFT); btn(HOME); shot("20b-seq-help-pattern"); btn(HOME); btn(LEFT); btn(HOME); shot("20c-seq-help-step"); btn(HOME)
btn(LEFT); btn(HOME); shot("20d-seq-help-grid"); btn(HOME)
# ---- MATRIX / ROUTER
btn(K3); shot("21-mtx-router")
pad(0); pad(5); pad(6)
pdown(10); enc(E3,-30); shot("22-mtx-router-hold-amount"); pup(10)
enc(E1,5); enc(E2,6); enc(E3,20); shot("23-mtx-router-cursor")
btn(F2); pad(3); pad(12); shot("24-mtx-router-top-right")
btn(F4); btn(F6); enc(E4,-2); shot("25-mtx-router-window")
touch(124+2*44, 93+1*13); touch(124+2*44, 93+1*13); enc(EA,-7); enc(EB,-7); btn(DPUSH); shot("26-mtx-router-nopads")   # R15: tap = cursor, tap again = plug
down(SHIFT); shot("26b-mtx-router-shift-held"); btn(F5); shot("26c-mtx-router-clrall-sure"); btn(F5); up(SHIFT); shot("26d-mtx-router-clrall-undo"); btn(F5)
# ---- SOURCES / SVS
btn(RIGHT); w(1.5); shot("27-mtx-sources"); btn(F2); enc(E2,1); enc(E1,10); enc(E4,60); w(1.2); shot("28-mtx-sources-pulser")
btn(F1)
btn(RIGHT); shot("29-mtx-svs"); btn(F1); enc(E1,20); btn(F2); btn(F3); shot("30-mtx-svs-row2"); btn(F1)
btn(HOME); shot("31-mtx-help"); btn(HOME)
btn(LEFT); btn(HOME); shot("31b-mtx-help-sources"); btn(HOME); btn(LEFT); btn(HOME); shot("31c-mtx-help-router"); btn(HOME); btn(RIGHT); btn(RIGHT)
# ---- a step latched on SEQ takes locks on another page
btn(K6); btn(LEFT); btn(LEFT); btn(LEFT); btn(F1); btn(K1); enc(E1,-30); shot("32-latched-step-on-another-page")
btn(K3); btn(RIGHT); btn(RIGHT); enc(E2,-25); shot("33-svs-locked")
btn(K6); btn(RIGHT); shot("34-seq-step-with-locks"); btn(F1); btn(STOP); shot("35-seq-step-stopped")
json.dump({"seconds":round(t[0]+0.5,1),"steps":steps},open(sys.argv[1],"w"),separators=(",",":"))
print(t[0])
