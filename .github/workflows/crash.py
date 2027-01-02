"""Writes the stack of the thread which has stopped, from a crash report of macOS."""
import json
import sys

with open(sys.argv[1], encoding="utf-8", errors="replace") as report:
    report.readline()  # The header
    data = json.load(report)
print("exception:", data.get("exception"), "termination:", data.get("termination"))
print("asi:", data.get("asi"))
images = data.get("usedImages", [])
thread = data.get("threads", [])[data.get("faultingThread", 0)]
print("thread:", thread.get("name"), thread.get("queue"))
for index, frame in enumerate(thread.get("frames", [])[:45]):
    image = images[frame["imageIndex"]].get("name", "?") if frame.get("imageIndex", -1) < len(images) else "?"
    print(index, image, frame.get("symbol", hex(frame.get("imageOffset", 0))), frame.get("symbolLocation", ""))
