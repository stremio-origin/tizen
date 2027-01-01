#!/usr/bin/env python3
"""The films of tests/manysubs: a minute of small video and one subtitle track per language, speaking at the same
moments, as the streaming services' releases have them; at a few of them only English and Italian do. Usage: make.py <folder>
  grouped.mkv  muxed by ffmpeg: the index names every track of a moment in ONE CuePoint
  single.mkv   muxed by mkvmerge (when it is installed): a CuePoint per track
  tracks.txt   each track's language, in the file's order"""
import os, shutil, subprocess, sys

LANGS = ("eng eng ara bul cat ces dan ger gre spa spa est fin fre fre heb hin hrv hun ind ita jpn kor may nob dut pol "
         "por por rum rus slo slv swe tha tur ukr vie chi chi").split()
CUES = 12
ALONE = (0, LANGS.index("ita"))  # these two speak at every moment, the others not at each third one (a sign only some languages translate)

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
stamp = lambda s: "00:%02d:%02d,000" % (s // 60, s % 60)
srts = []
for k, lang in enumerate(LANGS):
    p = os.path.join(out, "%02d.srt" % k)
    with open(p, "w") as f:
        for c in range(CUES):
            if c % 3 == 2 and k not in ALONE: continue
            f.write("%d\n%s --> %s\n%s %d line %d\n\n" % (c + 1, stamp(2 + c * 4), stamp(4 + c * 4), lang, k, c))
    srts.append(p)
with open(os.path.join(out, "tracks.txt"), "w") as f:
    f.write("\n".join(LANGS) + "\n")

video = os.path.join(out, "video.mkv")
run = lambda *a: subprocess.run(a, check=True, stdout=subprocess.DEVNULL)
run("ffmpeg", "-v", "error", "-y", "-f", "lavfi", "-i", "testsrc=size=320x180:rate=10:duration=60", "-c:v", "mpeg4", "-g", "20", video)
a = ["ffmpeg", "-v", "error", "-y", "-i", video]
for p in srts: a += ["-i", p]
a += ["-map", "0:v"]
for k in range(len(srts)): a += ["-map", "%d:s" % (k + 1)]
a += ["-c:v", "copy", "-c:s", "srt"]
for k, lang in enumerate(LANGS): a += ["-metadata:s:s:%d" % k, "language=" + lang]
run(*a, os.path.join(out, "grouped.mkv"))
if shutil.which("mkvmerge"):
    a = ["mkvmerge", "-q", "-o", os.path.join(out, "single.mkv"), video]
    for p, lang in zip(srts, LANGS): a += ["--language", "0:" + lang, p]
    run(*a)
