import os as _os
import sys as _sys
import subprocess as _sp
import re as _re
import pathlib as _pl



CC = "gcc"
# CFLAGS = "-g -Wall -fanalyzer"
CFLAGS = "-g -Wall -std=gnu17"
# SRC = "./csrc/**/*.c ./csrc/*.c"
SRC = "./csrc/*.c"
SRC_DIR = "./csrc"
INCLUDE_DIR = "./include"
INCLUDES = f"-I{INCLUDE_DIR}"
RAYLIB_VERSION = "6.0"
TMP_TXT = "mem_check_all.txt"
TEST_FILE = "./csrc/main.c"
LIBS = " -L./lib -lm -lyaml" 
LIBS += " -lraylib '-Wl,-rpath,$ORIGIN/lib'" # needed to point to .so files

if _os.uname().sysname == 'Linux':
    LIBS += " -lX11"
    OUT = "main"
    ZIP = ".tar.gz"
    UNZIP = "tar -xvf"
    if _os.uname().machine == "x86_64":
        OS_VERSION = "_linux_amd64"
    else:
        OS_VERSION = "_linux_arm64"

elif os.uname().sysname == 'Windows':
    LIBS += " -lgdi32 -lwinmm -Wl,--defsym,stat64i32=_stat64"
    OUT = "main.exe"
    ZIP = ".zip"
    UNZIP = "unzip"
    OS_VERSION = "_win64_mingw-w64"

def RUN_CMD(cmd):
    print(cmd)
    res:'_sp.CompletedProcess' = _sp.run(cmd, shell=True)
    if res.returncode:
        print(f"Returned non-zero exit status {res.returncode}")
        _sys.exit()


def build():
    RUN_CMD(f"{CC} {CFLAGS} {SRC} -o {OUT} {LIBS} {INCLUDES} -D__MAIN__")
    print("-- BUILD COMMAND COMPLETE --")

def clean():
    RUN_CMD("rm -rf ./build")
    RUN_CMD("rm -rf ./dist")
    RUN_CMD("rm -rf ./.flatpak-builder")
    RUN_CMD("rm -f *.AppImage")
    RUN_CMD(f"rm -f {OUT}")
    RUN_CMD(f"rm -f {SRC_DIR}/**/*.o")
    RUN_CMD(f"rm -f {SRC_DIR}/*.o")
    RUN_CMD("rm -f *.a")
    RUN_CMD(f"rm -f {TMP_TXT}")

# clean_all: clean

def clean_all():
    clean()
    RUN_CMD("rm -rf ./lib")
    RUN_CMD("rm -rf ./.raylib")
    RUN_CMD("rm -rf **.tar*")
    RUN_CMD("rm -rf **.zip*")

def test_lib():
    print([str(filename) for filename in _pl.Path(".").glob(f"{SRC_DIR}/*.c")])
    for filename in _pl.Path(".").glob(f"{SRC_DIR}/*.c"):
        print(filename)
        RUN_CMD(
            f"{CC} {CFLAGS} -c {filename} -o "\
            f"{str(filename)[:-2]}.o {INCLUDES}"
        )
    RUN_CMD(f"ar rcs ./lib/librca_core.a {SRC_DIR}/*.o")

def debug(): pass

def format():
    # RUN_CMD(f"clang-format -i {SRC_DIR}/**/*.*")
    RUN_CMD(f"clang-format -i {SRC_DIR}/*.*")
    RUN_CMD(f"clang-format -i {INCLUDE_DIR}/*.*")

def get_raylib(): pass
def get_raylib_web(): pass
def get_deps(): pass

def help():
    print(f"No command selected. Must be one of:\n{COMMAND_TXT}")

def mem_all():
    mains = []
    for filname in _pl.Path('.').glob("./csrc/*.c"):
        with open(filname) as f:
            mains += [
                line.strip().replace("#ifdef __", "").replace("_TEST__", "") 
                for line in f.readlines() 
                if "TEST" in line
            ]
    
    mem_check(mains)

def mem_check(tests:list[str]):
    for main in tests:
        main = main.upper() if "MAIN" not in main.upper() else ""
        if not main: continue
        print(f"--- MEM TESTING {main} ---\n")
        RUN_CMD(
            f"{CC} {CFLAGS} {SRC} -o {OUT} {LIBS}  {INCLUDES} "\
            f"-D__{main}_TEST__"
        )
        RUN_CMD(f"valgrind --leak-check=full ./{OUT}")
        print(f"\n--- MEM TEST OF {main} COMPLETE ---")

def mem_run():
    build()
    RUN_CMD(f"valgrind --leak-check=full ./{OUT}")
    print(f"\n--- MEM TEST COMPLETE ---")

def run():
    build()
    RUN_CMD(f"./{OUT}")

def test(tests:list[str]):
    for main in tests:
        main = main.upper() if "MAIN" not in main.upper() else ""
        if not main: continue
        print(f"--- TESTING {main} ---\n")
        RUN_CMD(
            f"{CC} {CFLAGS} {SRC} -o {OUT} {LIBS}  {INCLUDES} "\
            f"-D__{main}_TEST__"
        )
        RUN_CMD(f"./{OUT}")
        print(f"\n--- TEST OF {main} COMPLETE ---")


def test_all():
    mains = []
    for filname in _pl.Path('.').glob("./csrc/*.c"):
        with open(filname) as f:
            mains += [
                line.strip().replace("#ifdef __", "").replace("_TEST__", "") 
                for line in f.readlines() 
                if "TEST" in line
            ]
    
    test(mains)

def web(): pass


COMMAND_TXT = [
    thing 
    for thing in list(globals().keys()) 
    if thing == thing.lower() and not thing.startswith("_")
]

if __name__ == "__main__":

    if len(_sys.argv) < 2:
        help()
    else:
        if _sys.argv[1] not in COMMAND_TXT:
            raise ValueError(f"invalid command supplied: '{_sys.argv[1]}'")
        recipe = globals()[_sys.argv[1]]
        if len(_sys.argv) > 2:
            recipe(_sys.argv[2:])
        else:
            recipe()
