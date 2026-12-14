"""Run import and index regressions using the Android library code on JDK 17."""
import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

tests = Path(__file__).resolve().parent
java = tests.parent / 'java'
jdk = Path(os.environ['JAVA_HOME']) / 'bin'
sdk = Path(os.environ['ANDROID_HOME']) / 'platforms' / 'android-35' / 'android.jar'
json_jar = Path(os.environ['JSON_JAR']).resolve()
if not sdk.is_file() or not json_jar.is_file():
    raise SystemExit('Set ANDROID_HOME and JSON_JAR to an SDK and an org.json runtime JAR.')
suffix = '.exe' if os.name == 'nt' else ''
catalog = tests.parent.parent / 'catalog.json'
classes = ['Chart', 'Packs', 'Shelf', 'Discovery', 'LibraryMatches', 'AudioCheck',
           'FrameTarget', 'FpsLayout', 'StartupConfig']
checks = ['ImportTest', 'StoreStatusTest', 'StartupConfigTest', 'FrameTargetTest', 'FpsLayoutTest']
sources = [java / (name + '.java') for name in classes] + list((tests / 'host').glob('*.java'))
sources.extend(tests / (name + '.java') for name in checks)
with TemporaryDirectory(prefix='ez-checks-') as folder:
    cp = os.pathsep.join((folder, str(json_jar), str(sdk)))
    subprocess.run([jdk / ('javac' + suffix), '--release', '8', '-encoding', 'UTF-8',
                    '-d', folder, '-cp', cp, *sources], check=True)
    for check in checks:
        subprocess.run([jdk / ('java' + suffix), '-Dfile.encoding=UTF-8', '-cp', cp,
                        'org.dynamiteez.android.' + check, catalog], check=True)
