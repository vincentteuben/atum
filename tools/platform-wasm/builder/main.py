"""PlatformIO adapter for ATUM's standalone WASM build script."""
from pathlib import Path
import subprocess
import sys
from SCons.Script import Default, DefaultEnvironment

env = DefaultEnvironment()
env.Replace(PROGNAME="atum", PROGSUFFIX=".wasm")
root = Path(env.subst("$PROJECT_DIR"))
output = Path(env.subst("$BUILD_DIR"))
script = root / "tools" / "wasm.py"


def invoke(action):
    return subprocess.call([sys.executable, str(script), action,
                            "--build-dir", str(output)])


def build_action(target, source, env):
    return invoke("build")


def run_action(target, source, env):
    return invoke("serve")


artifacts = env.Command(
    [str(output / "atum.wasm"), str(output / "index.html")],
    [str(root / "src" / "main.cpp"), str(root / "targets" / "wasm" / "index.html"),
     str(script)],
    env.VerboseAction(build_action, "Building ATUM WASM"),
)
Default(env.Alias("buildprog", artifacts))
env.AddCustomTarget("run", artifacts, run_action,
                    title="Run ATUM in browser",
                    description="Build WASM, start a local server and open the browser")
