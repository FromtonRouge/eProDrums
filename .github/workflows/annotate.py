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
# The names are on the next lines
for index, line in enumerate(lines):
    if "Undefined symbols" in line:
        errors += [text[:300] for text in lines[index+1:index+40]]
        break
if errors:
    annotate("Errors", "\n".join(errors[:100]))

# What a test which stops at once has written
aborted = [index for index, line in enumerate(lines) if "Subprocess aborted" in line or "SEGFAULT" in line or "Exception:" in line]
for index in aborted[:1] + aborted[-1:]:
    output = []
    for line in lines[index+1:index+60]:
        if re.match(r"\s*(Start +\d+:|\d+/\d+ Test)", line):
            if output:
                break
            continue
        if line.strip():
            output.append(line[:400])
    name = re.search(r"Test +#\d+: (\w+)", lines[index])
    annotate("Output of " + (name.group(1) if name else "a test"), "\n".join(output) or "Nothing was written")
annotate("End of the log", "\n".join(line[:300] for line in lines[-60:]))
if len(sys.argv)>3 and os.path.exists(sys.argv[3]):
    annotate("Backtrace of a stopped test", "\n".join(line[:300] for line in read(sys.argv[3])[-80:]))

# Library that vcpkg could not build
if any("BUILD_FAILED" in line for line in lines):
    for path in sorted(glob.glob(os.path.join(sys.argv[2], "*", "*.log")), key=os.path.getmtime)[-3:]:
        annotate(os.path.basename(path), "\n".join(read(path)[-40:]))
