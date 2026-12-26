# Po kompilacji gry zapisuje jej program jako sdcard/<gra>.bin, gotowy do skopiowania na karte SD
# dla programu multiloader. Dziala tez wtedy, gdy nic sie nie zmienilo, a pliku w sdcard brakuje.
import filecmp
import os
import shutil

Import("env")

name = env.subst("$PIOENV")


def copy_game_bin(target, source, env):
    program = source[0].get_abspath()
    copy = target[0].get_abspath()
    if os.path.isfile(copy) and filecmp.cmp(program, copy, shallow=False):
        return
    os.makedirs(os.path.dirname(copy), exist_ok=True)
    shutil.copyfile(program, copy)
    print("SD card file: sdcard/%s.bin" % name)


if name != "multiloader":
    # Kopia jest osobnym celem sprawdzanym przy kazdej kompilacji, takze gdy program sie nie zmienil.
    copy = env.Command(
        os.path.join("$PROJECT_DIR", "sdcard", name + ".bin"),
        "$BUILD_DIR/${PROGNAME}.bin",
        env.Action(copy_game_bin, None),
    )
    env.Precious(copy)
    env.AlwaysBuild(copy)
    env.Depends(env.Alias("buildprog"), copy)
    env.Depends(env.Alias("upload"), copy)
