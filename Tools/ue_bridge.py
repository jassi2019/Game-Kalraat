"""Editor ke andar chalne wala chhota 'bridge'.
Saved/Bridge/ folder mein jo bhi cmd_*.py file aati hai use editor ke andar chala deta hai
aur nateeja usi naam ki .out file mein likh deta hai. Isse editor band kiye bina kaam ho jata hai.
Launch: UnrealEditor.exe <project> -ExecCmds="py C:/Unreal/Kaalraat/Tools/ue_bridge.py"
"""
import unreal, os, time, glob, traceback, io, contextlib
DIR = os.path.join(unreal.Paths.project_saved_dir(), "Bridge")
os.makedirs(DIR, exist_ok=True)
_state = {"busy": False, "last": 0.0}
G = {"unreal": unreal}

def _tick(dt):
    if _state["busy"]: return                 # screenshot jaise calls tick ko dobara bula dete hain
    now = time.time()
    if now - _state["last"] < 0.5: return
    _state["last"] = now
    files = sorted(glob.glob(os.path.join(DIR, "cmd_*.py")))
    if not files: return
    _state["busy"] = True
    f = files[0]
    buf = io.StringIO()
    try:
        src = open(f, encoding="utf-8").read()
        os.remove(f)
        with contextlib.redirect_stdout(buf):
            exec(compile(src, f, "exec"), G)
        buf.write("\nBRIDGE_OK")
    except Exception:
        buf.write("\n" + traceback.format_exc() + "\nBRIDGE_FAIL")
    finally:
        open(f[:-3] + ".out", "w", encoding="utf-8").write(buf.getvalue())
        _state["busy"] = False

unreal.register_slate_post_tick_callback(_tick)
unreal.log("KR_BRIDGE ready: " + DIR)
