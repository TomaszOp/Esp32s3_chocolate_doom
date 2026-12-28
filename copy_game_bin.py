# Przygotowuje w katalogu sdcard pliki do skopiowania na karte SD: readme.txt i katalog MAIN_DIR
# z include/config.h (domyslnie HellBox). Po kompilacji gry zapisuje jej program jako
# sdcard/<MAIN_DIR>/bin/<gra>.bin dla programu multiloader. Dziala tez wtedy, gdy nic sie nie
# zmienilo, a pliku w sdcard brakuje.
import filecmp
import os
import re
import shutil
import sys

Import("env")

README = """\
PL
==
Skopiuj katalog {dir} do glownego katalogu karty SD.

  {dir}/bin    programy gier (.bin), zapisuje je tu kompilacja
  {dir}/wad    pliki WAD z wlasnych kopii gier, np. doom.wad
  {dir}/save   zapisy gier i ustawienia, tworza go gry na karcie

Nazwe katalogu {dir} ustawia MAIN_DIR w pliku include/config.h.
Po jej zmianie skompiluj od nowa wszystkie gry i multiloader
i zmien nazwe katalogu na karcie.

EN
==
Copy the {dir} directory to the main directory of the SD card.

  {dir}/bin    game programs (.bin), saved here by the build
  {dir}/wad    WAD files from your own copies of the games, e.g. doom.wad
  {dir}/save   saved games and settings, created by the games on the card

The name of the {dir} directory is set by MAIN_DIR in include/config.h.
After changing it build all games and the multiloader again
and rename the directory on the card.
"""

name = env.subst("$PIOENV")
project = env.subst("$PROJECT_DIR")


def read_main_dir():
    with open(os.path.join(project, "include", "config.h"), encoding="utf-8") as config:
        found = re.findall(r'^[ \t]*#[ \t]*define[ \t]+MAIN_DIR[ \t]+"([^"\n]*)"', config.read(), re.MULTILINE)
    if len(found) != 1 or not re.fullmatch(r"[A-Za-z0-9_-]{1,32}", found[0]):
        sys.exit('Error: include/config.h must define MAIN_DIR once, as 1-32 characters: '
                 'letters a-z and A-Z, digits, _ and -, for example "HellBox".')
    return found[0]


def prepare_card(main_dir):
    for directory in ("bin", "wad"):
        os.makedirs(os.path.join(project, "sdcard", main_dir, directory), exist_ok=True)
    path = os.path.join(project, "sdcard", "readme.txt")
    text = README.format(dir=main_dir)
    if os.path.isfile(path):
        with open(path, encoding="utf-8", errors="replace") as readme:
            if readme.read() == text:
                return
    with open(path, "w", encoding="utf-8") as readme:
        readme.write(text)


def copy_game_bin(target, source, env):
    program = source[0].get_abspath()
    copy = target[0].get_abspath()
    if os.path.isfile(copy) and filecmp.cmp(program, copy, shallow=False):
        return
    os.makedirs(os.path.dirname(copy), exist_ok=True)
    shutil.copyfile(program, copy)
    print("SD card file: %s" % os.path.relpath(copy, project))


main_dir = read_main_dir()
if not env.IsCleanTarget():
    prepare_card(main_dir)

if name != "multiloader":
    # Kopia jest osobnym celem sprawdzanym przy kazdej kompilacji, takze gdy program sie nie zmienil.
    copy = env.Command(
        os.path.join("$PROJECT_DIR", "sdcard", main_dir, "bin", name + ".bin"),
        "$BUILD_DIR/${PROGNAME}.bin",
        env.Action(copy_game_bin, None),
    )
    env.Precious(copy)
    env.AlwaysBuild(copy)
    env.Depends(env.Alias("buildprog"), copy)
    env.Depends(env.Alias("upload"), copy)
