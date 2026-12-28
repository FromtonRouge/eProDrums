"""Displays the errors of the last step on the page of the run: annotate.py step.log buildtrees"""

import glob
import os
import re
import sys


def annotate(title, text):
    text = text[-6000:]
    for character, code in (("%", "%25"), ("\r", ""), ("\n", "%0A")):
        text = text.replace(character, code)
    print("::error title=%s::%s" % (title, text))


def read(path):
    with open(path, encoding="utf-8", errors="replace") as file:
        return file.read().splitlines()


# Always there on a computer without sound card and without screen
NOISE = re.compile(r"^ALSA lib|propagateSizeHints")

lines = [line for line in read(sys.argv[1]) if not NOISE.search(line)] if os.path.exists(sys.argv[1]) else []
errors = [line for line in lines if re.search(r"error[: ]|undefined reference|Undefined symbols|FAILED|\.cpp\(\d+\)|\*\*\*", line, re.I)]
if errors:
    annotate("Errors", "\n".join(errors[:60]))
annotate("End of the log", "\n".join(lines[-60:]))

# Library that vcpkg could not build
if any("BUILD_FAILED" in line for line in lines):
    for path in sorted(glob.glob(os.path.join(sys.argv[2], "*", "*.log")), key=os.path.getmtime)[-3:]:
        annotate(os.path.basename(path), "\n".join(read(path)[-40:]))
