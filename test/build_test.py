"""Check build/run order and failure propagation without a compiler."""
import os
import pathlib
import shutil
import subprocess
import tempfile

with tempfile.TemporaryDirectory() as tmp:
    root = pathlib.Path(tmp)
    shutil.copyfile(pathlib.Path(__file__).resolve().parents[1] / 'build.sh', root / 'build.sh')
    (root / 'tools').mkdir()
    (root / 'tools/build_ipad.sh').write_text('echo IPAD_DIRECT\nexit "$RUN_STATUS"\n')
    bin_dir = root / 'bin'
    bin_dir.mkdir()

    def script(path, body):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('#!/bin/sh\n' + body)
        path.chmod(0o755)

    script(bin_dir / 'uname', 'echo "$HOST_OS"\n')
    script(bin_dir / 'pio', 'echo "BUILD $*"\nexit "$BUILD_STATUS"\n')
    script(bin_dir / 'xdg-open', 'test -f "$1" || exit 6\necho OPEN\n')
    script(bin_dir / 'cygpath', 'echo "$2"\n')
    script(bin_dir / 'cmd.exe', 'test -f "$4" || exit 6\necho OPEN\n')
    for target in ('ubuntu', 'null', 'windows'):
        name = 'program.exe' if target == 'windows' else 'program'
        script(root / '.pio/build' / target / name,
               'echo "RUN ' + target + '"\n' + ('if [ "$RUN_STATUS" = 0 ]; then touch "$2"; fi\n' if target in ('ubuntu', 'windows') else '') + 'exit "$RUN_STATUS"\n')

    def run(*args, host='Linux', build=0, status=0, display=':0', no_open='0'):
        env = dict(os.environ, PATH=str(bin_dir) + os.pathsep + os.environ['PATH'],
                   HOST_OS=host, BUILD_STATUS=str(build), RUN_STATUS=str(status),
                   DISPLAY=display, WAYLAND_DISPLAY='', ATUM_NO_OPEN=no_open)
        return subprocess.run(['sh', str(root / 'build.sh'), *args], cwd=bin_dir,
                              env=env, capture_output=True, text=True)

    for args, host, target in [((), 'Linux', 'ubuntu'), ((), 'MINGW64_NT', 'windows'),
                               (('null',), 'Linux', 'null')]:
        r = run(*args, host=host)
        assert r.returncode == 0 and r.stdout.splitlines() == [f'BUILD run -e {target}', f'RUN {target}'] + (['OPEN'] if target in ('ubuntu', 'windows') else [])
    r = run(no_open='1')
    assert r.returncode == 0 and 'OPEN' not in r.stdout and 'FLAME:' in r.stdout
    r = run('windows', no_open='1')
    assert r.returncode == 0 and 'OPEN' not in r.stdout and 'FLAME:' in r.stdout
    r = run('windows', status=9)
    assert r.returncode == 9 and 'OPEN' not in r.stdout
    # Ubuntu still opens only after the combined FLAME/BURNER run succeeds.
    r = run(display='')
    assert r.returncode == 0 and 'OPEN' not in r.stdout
    r = run(build=7)
    assert r.returncode == 7 and 'RUN' not in r.stdout
    r = run(status=9)
    assert r.returncode == 9 and 'RUN ubuntu' in r.stdout and 'OPEN' not in r.stdout
    for host in ('Darwin', 'iOS', 'iPadOS'):
        r = run(host=host)
        assert r.returncode == 0 and r.stdout.splitlines() == ['IPAD_DIRECT']
    r = run('ipad')
    assert r.returncode == 0 and r.stdout.splitlines() == ['IPAD_DIRECT']
    r = run('ipad', status=9)
    assert r.returncode == 9
    r = run(host='UnknownOS')
    assert r.returncode == 1 and not r.stdout
    for target in ('llm',):
        r = run(target)
        assert r.returncode == 0 and r.stdout.splitlines() == [f'BUILD run -e {target}', f'Open .pio/build/{target}/spark.html or transfer.html in the target host.']
    print('BUILD TEST PASS | native auto-run, build failure, exit status, target selection')
