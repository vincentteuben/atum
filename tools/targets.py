Import("env")
import pathlib, subprocess, sys
root = pathlib.Path(env.subst("$PROJECT_DIR"))

def check(target, source, env):
    subprocess.check_call([sys.executable, str(root / "tools/check.py")], cwd=root)

def spark(target, source, env):
    subprocess.check_call([sys.executable, str(root / "tools/wasm.py"), env.subst("$PIOENV")], cwd=root)

env.AddCustomTarget("check", None, check, title="SPARK native tests")
if env.subst("$PIOENV") in ("ipad", "llm"):
    env.AddCustomTarget("spark", None, spark, title="SPARK WebAssembly")

if env.subst("$PIOENV") in ("null", "ubuntu", "windows"):
    subprocess.check_call([sys.executable, str(root / "tools/build_kernel.py"),
                           str(root / ".pio/build" / env.subst("$PIOENV") / "kernel.img")], cwd=root)
