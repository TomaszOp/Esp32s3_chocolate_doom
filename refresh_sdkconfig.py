# PlatformIO tworzy plik sdkconfig.<env> tylko raz i nie widzi pozniejszych zmian
# w sdkconfig.defaults. Ten skrypt usuwa stary plik, zeby powstal na nowo.
import os

Import("env")

project = env.subst("$PROJECT_DIR")
generated = os.path.join(project, "sdkconfig." + env.subst("$PIOENV"))
defaults = [os.path.join(project, "sdkconfig.defaults")]
if env.subst("$PIOENV") == "multiloader":
    defaults.append(os.path.join(project, "sdkconfig.multi.defaults"))

if os.path.isfile(generated) and max(map(os.path.getmtime, defaults)) > os.path.getmtime(generated):
    print("sdkconfig.defaults has changed, regenerating the ESP-IDF configuration")
    os.remove(generated)
