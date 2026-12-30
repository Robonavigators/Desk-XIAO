#!/usr/bin/env python3
"""One source for the TFT's 100 faces and the browser's matching previews."""
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# Inspired by Desk-Companion's parameter table, with original vector artwork.
# Stable IDs: append new entries rather than reorder these lines.
RECIPES = """# name|category|left eye|right eye|mouth|brows|extra|gaze|motion
Neutral|Everyday|round|round|flat|none|none|center|idle
Happy|Happy|smile|smile|grin|up|none|center|bounce
Sleepy|Calm|closed|closed|tiny|none|zzz|center|breathe
Curious|Curious|round|wide|smirk|one|question|right|sway
Sad|Sad|droop|droop|frown|sad|none|down|breathe
Angry|Intense|angry|angry|grit|angry|none|center|shake
Surprised|Curious|ring|ring|open|up|exclaim|center|bounce
Love|Happy|heart|heart|smile|none|hearts|center|idle
Wink|Playful|wink|round|smirk|one|none|right|idle
Confused|Curious|ring|half|zigzag|one|question|left|sway
Scared|Intense|shock|pill|wave|sad|sweat|center|shake
Bored|Calm|half|half|flat|none|none|left|breathe
Excited|Happy|star|star|grin|up|sparkles|center|bounce
Crying|Sad|downarc|downarc|open|sad|tears|down|shake
Laughing|Happy|smile|smile|laugh|none|none|center|bounce
Suspicious|Curious|half|narrow|smirk|one|none|left|idle
Dizzy|Special|spiral|spiral|zigzag|none|stars|center|sway
Sick|Special|cross|half|wave|sad|sweat|down|breathe
Cool|Playful|shade|shade|smirk|none|none|center|idle
Shocked|Intense|shock|shock|bigopen|up|exclaim|center|shake
Annoyed|Intense|half|half|flat|angry|anger|right|idle
Thinking|Curious|half|round|tiny|one|thought|up|sway
Embarrassed|Sad|small|small|wave|sad|blush|down|breathe
Proud|Happy|half|half|grin|up|sparkles|center|idle
Worried|Sad|ring|ring|frown|sad|sweat|down|shake
Blink|Everyday|closed|closed|flat|none|none|center|idle
Jealous|Intense|narrow|half|frown|angry|none|left|shake
Grumpy|Intense|angry|half|frown|angry|none|down|breathe
Mischievous|Playful|slant|round|smirk|one|sparkles|right|sway
Shy|Calm|small|wink|tiny|sad|blush|down|breathe
Nervous|Sad|ring|small|grit|sad|sweat|right|shake
Ecstatic|Happy|star|smile|laugh|up|confetti|center|bounce
Frustrated|Intense|clench|clench|wave|angry|steam|center|shake
Hopeful|Happy|wide|wide|smile|up|sparkles|up|idle
Grateful|Happy|smile|smile|smile|sad|hearts|center|breathe
Nostalgic|Calm|half|droop|smile|sad|thought|left|breathe
Determined|Intense|slant|slant|grit|angry|none|center|idle
Playful|Playful|round|wink|tongue|up|sparkles|right|bounce
Sarcastic|Playful|narrow|round|smirk|one|none|up|sway
Smug|Playful|half|half|smirk|up|none|right|idle
Guilty|Sad|small|droop|tiny|sad|sweat|down|breathe
Relieved|Calm|closed|closed|smile|up|sweat|center|breathe
Anxious|Sad|wide|ring|wave|sad|sweat|left|shake
Content|Calm|smile|smile|tiny|none|none|center|breathe
Irritated|Intense|narrow|narrow|grit|angry|anger|center|shake
Amused|Happy|half|smile|smirk|one|none|right|bounce
Skeptical|Curious|narrow|wide|flat|one|question|right|idle
Horrified|Intense|ring|wide|bigopen|sad|sweat|center|shake
Peaceful|Calm|closed|closed|smile|none|none|center|breathe
Starstruck|Happy|star|star|open|up|stars|center|bounce
Drowsy|Calm|half|closed|tiny|none|zzz|down|breathe
Puzzled|Curious|small|wide|zigzag|sad|question|right|sway
Devious|Playful|slant|slant|smirk|angry|none|left|idle
Humble|Calm|downcast|downcast|smile|sad|none|down|breathe
Optimistic|Happy|round|wide|grin|up|sun|up|bounce
Pessimistic|Sad|downcast|half|frown|sad|thought|down|breathe
Focused|Curious|narrow|narrow|flat|angry|target|center|idle
Daydreaming|Calm|wide|half|smile|none|thought|up|sway
Miserable|Sad|downarc|downarc|sob|sad|waterfall|down|breathe
Cheeky|Playful|wink|slant|tongue|one|blush|left|bounce
Alert|Everyday|pill|pill|flat|up|exclaim|center|idle
Calm|Calm|half|half|smile|none|none|center|breathe
Furious|Intense|flame|flame|roar|angry|steam|center|shake
Tearful|Sad|ring|droop|tiny|sad|tears|down|breathe
Hysterical|Happy|smile|smile|laugh|up|tears|center|bounce
Smitten|Happy|heart|round|smile|up|hearts|right|bounce
Joyful|Happy|smile|star|grin|up|sun|center|bounce
Delighted|Happy|round|smile|laugh|up|sparkles|center|bounce
Tickled|Playful|chevron|chevron|giggle|none|blush|center|bounce
Giggling|Happy|closed|smile|grin|none|sparkles|center|bounce
Celebrating|Happy|confettiEye|confettiEye|laugh|up|confetti|center|bounce
Affectionate|Happy|heart|heart|tiny|sad|blush|center|breathe
Kissy|Playful|closed|wink|kiss|none|hearts|center|sway
Silly|Playful|cross|round|tongue|one|none|right|bounce
Goofy|Playful|wide|small|tongue|up|none|left|sway
Teasing|Playful|wink|half|tongue|one|sparkles|right|bounce
Sneaky|Playful|narrow|slant|smirk|angry|thought|left|sway
Innocent|Calm|pupil|pupil|tiny|sad|blush|up|idle
Refreshed|Calm|crescent|crescent|grin|up|sun|center|breathe
Meditating|Calm|closed|closed|flat|none|halo|center|breathe
Dreaming|Calm|closed|smile|smile|none|zzz|center|breathe
Distracted|Curious|round|half|flat|one|stars|right|sway
Observant|Curious|wide|round|tiny|one|target|left|idle
Amazed|Curious|star|ring|bigopen|up|sparkles|center|bounce
Perplexed|Curious|ring|spiral|zigzag|one|question|center|sway
Snooping|Curious|small|narrow|tiny|one|target|right|sway
Disappointed|Sad|downarc|half|flat|sad|thought|down|breathe
Lonely|Sad|small|small|frown|sad|tears|down|breathe
Exhausted|Sad|half|half|open|sad|zzz|down|breathe
Startled|Intense|wide|small|open|up|exclaim|center|shake
Panicked|Intense|ring|ring|wave|sad|steam|center|shake
Defiant|Intense|slant|narrow|grit|angry|none|right|idle
Disgusted|Intense|narrow|cross|zigzag|angry|sweat|left|shake
Robot|Special|pixel|pixel|robotbar|none|antenna|center|idle
Glitch|Special|cross|diamond|zigzag|one|pixels|center|shake
Alien|Special|diamond|diamond|tiny|up|antenna|center|sway
Pirate|Special|patch|pupil|smirk|one|none|right|idle
Cyclops|Special|cyclops|none|grin|up|none|center|bounce
Pixel Joy|Special|square|square|grin|up|pixels|center|bounce
Power Saving|Special|narrow|closed|flat|none|battery|center|breathe"""
MOTIONS = {"idle": 0, "bounce": 1, "sway": 2, "shake": 3, "breathe": 4}
GAZES = {"center": (0, 0), "left": (-5, 0), "right": (5, 0),
         "up": (0, -4), "down": (0, 4)}

# A command is seven bytes: primitive/background flag, then six parameters.
# Coordinates are in the TFT's 160x128 space. No raster assets or external fonts.
class Face:
    def __init__(self):
        self.commands = []

    def add(self, op, *coords, bg=False):
        values = [op + (8 if bg else 0), *map(int, coords)]
        values += [0] * (7 - len(values))
        assert len(values) == 7 and all(0 <= x <= 255 for x in values), values
        self.commands.append(values)

    def rect(self, x, y, w, h, r=4, bg=False):
        self.add(0, x, y, w, h, r, bg=bg)

    def ellipse(self, x, y, rx, ry, bg=False):
        self.add(1, x, y, rx, ry, bg=bg)

    def ring(self, x, y, rx, ry, thickness=2, bg=False):
        self.add(2, x, y, rx, ry, thickness, bg=bg)

    def line(self, x, y, x2, y2, width=3, bg=False):
        self.add(3, x, y, x2, y2, width, bg=bg)

    def triangle(self, a, b, c, bg=False):
        self.add(4, *a, *b, *c, bg=bg)

    def poly(self, points, width=3, bg=False):
        for a, b in zip(points, points[1:]):
            self.line(*a, *b, width, bg=bg)

    def solid(self, points, center, bg=False):
        for a, b in zip(points, points[1:] + points[:1]):
            self.triangle(center, a, b, bg=bg)

    def star(self, x, y, r, bg=False):
        pts = [(round(x + math.cos(i * math.pi / 5 - math.pi / 2) * (r if i % 2 == 0 else r * .45)),
                round(y + math.sin(i * math.pi / 5 - math.pi / 2) * (r if i % 2 == 0 else r * .45)))
               for i in range(10)]
        self.solid(pts, (x, y), bg=bg)

    def heart(self, x, y, r):
        self.ellipse(x-r//2, y-r//3, r//2+2, r//2+2)
        self.ellipse(x+r//2, y-r//3, r//2+2, r//2+2)
        self.triangle((x-r, y), (x+r, y), (x, y+r))

    def eye(self, kind, x, side, gaze):
        y = 43
        gx, gy = gaze
        if kind == "none":
            return
        if kind == "cyclops":
            x = 80
            self.rect(x-33, y-22, 66, 44, 16)
            self.ellipse(x+gx, y+gy, 12, 12, bg=True)
        elif kind in ("round", "wide", "small", "square"):
            w, h, r = {"round": (42, 44, 13), "wide": (40, 50, 17),
                       "small": (28, 32, 12), "square": (42, 40, 5)}[kind]
            self.rect(x-w//2, y-h//2, w, h, r)
            self.ellipse(x+gx, y+gy, 7 if kind == "small" else 9, 8 if kind == "small" else 10, bg=True)
        elif kind == "flame":
            self.solid([(x-24,y-18),(x+24,y-18),(x+side*13,y+20),(x-side*18,y+14)],(x,y))
            self.triangle((x-7,y-6),(x+7,y-6),(x,y+9),bg=True)
        elif kind == "downarc":
            self.poly([(x-21,y-5),(x-12,y+5),(x,y+10),(x+12,y+5),(x+21,y-5)],4)
        elif kind == "pixel":
            self.rect(x-22,y-18,44,36,1)
            self.rect(x-16,y-12,32,24,0,bg=True)
            self.rect(x+gx-5,y+gy-5,10,10,0)
        elif kind == "shock":
            self.ellipse(x,y,20,25)
            self.ellipse(x+gx,y+gy,4,5,bg=True)
        elif kind == "pill":
            self.rect(x-12,y-25,24,50,12)
            self.ellipse(x+gx//2,y+gy,6,11,bg=True)
        elif kind == "chevron":
            self.poly([(x-17,y+7),(x,y-13),(x+17,y+7)],5)
            self.line(x-8,y+10,x+8,y+10,3)
        elif kind == "clench":
            self.poly([(x+side*19,y-15),(x-side*9,y),(x+side*19,y+15)],6)
        elif kind == "crescent":
            self.ellipse(x,y,22,17)
            self.ellipse(x,y+7,18,14,bg=True)
        elif kind == "downcast":
            self.ring(x,y+4,20,15,3)
            self.ellipse(x+gx,y+10,6,5)
            self.line(x-21,y-10,x+21,y-10,3)
        elif kind == "pupil":
            self.ring(x,y,21,25,3)
            self.ellipse(x+gx,y+gy,13,15)
            self.ellipse(x+gx-5,y+gy-6,4,4,bg=True)
        elif kind == "confettiEye":
            self.star(x,y,20)
            self.ellipse(x,y,6,6,bg=True)
        elif kind == "slant":
            self.solid([(x-22,y+side*10-8),(x+22,y-side*10-8),(x+22,y+14),(x-22,y+14)],(x,y+4))
            self.ellipse(x+gx,y+5,6,6,bg=True)
        elif kind in ("half", "narrow", "angry", "droop"):
            if kind == "narrow":
                self.rect(x-22, y-9, 44, 18, 6)
                self.ellipse(x+gx, y, 7, 6, bg=True)
            else:
                self.rect(x-22, y-19, 44, 38, 10)
                tilt = (11 if kind in ("angry", "slant") else -10 if kind == "droop" else 0) * side
                self.triangle((x-23, y-21), (x+23, y-21), (x+23, y-7+tilt), bg=True)
                self.triangle((x-23, y-21), (x-23, y-7-tilt), (x+23, y-7+tilt), bg=True)
                self.ellipse(x+gx, y+6+gy//2, 8, 7, bg=True)
        elif kind == "ring":
            self.ring(x, y, 21, 24, 3)
            self.ellipse(x+gx, y+gy, 6, 6)
        elif kind == "closed":
            self.rect(x-20, y, 40, 5, 2)
        elif kind in ("smile", "wink"):
            self.poly([(x-20,y+7),(x-12,y-3),(x,y-8),(x+12,y-3),(x+20,y+7)], 4)
            if kind == "wink":
                self.line(x-15, y+5, x+15, y+5, 3)
        elif kind == "cross":
            self.line(x-14,y-15,x+14,y+15,5)
            self.line(x+14,y-15,x-14,y+15,5)
        elif kind == "star":
            self.star(x,y,22)
        elif kind == "heart":
            self.heart(x,y,19)
        elif kind == "spiral":
            pts = []
            for i in range(25):
                a = i * math.pi / 6
                r = 2 + i * .8
                pts.append((round(x + math.cos(a)*r),round(y + math.sin(a)*r)))
            self.poly(pts,3)
        elif kind == "diamond":
            self.solid([(x,y-24),(x+21,y),(x,y+24),(x-21,y)],(x,y))
            self.ellipse(x+gx,y+gy,7,8,bg=True)
        elif kind == "shade":
            self.rect(x-24,y-14,48,26,7)
            self.line(x-14,y-6,x-3,y-10,3,bg=True)
            self.line(x-5,y-6,x+6,y-10,3,bg=True)
        elif kind == "patch":
            self.rect(x-22,y-19,44,38,12)
            self.line(x-29,y-24,x+22,y+24,3)
        else:
            raise ValueError(kind)

    def brow(self, kind, left, right):
        if kind == "none":
            return
        y = 12
        if kind == "up":
            self.poly([(left-16,y+4),(left,y),(left+16,y+4)],3)
            self.poly([(right-16,y+4),(right,y),(right+16,y+4)],3)
        elif kind == "one":
            self.line(left-16,y+6,left+16,y,3)
            self.line(right-15,y+7,right+15,y+7,3)
        elif kind == "sad":
            self.line(left-16,y+9,left+16,y,3)
            self.line(right-16,y,right+16,y+9,3)
        elif kind == "angry":
            self.line(left-16,y,left+16,y+9,4)
            self.line(right-16,y+9,right+16,y,4)
        else:
            raise ValueError(kind)

    def mouth(self, kind):
        x,y = 80,81
        if kind == "flat":
            self.rect(x-15,y,30,4,2)
        elif kind == "tiny":
            self.ellipse(x,y+2,6,4)
        elif kind in ("smile","frown"):
            amp = 10 if kind == "smile" else -10
            self.poly([(x-23,y),(x-15,y+amp*3//4),(x,y+amp),
                       (x+15,y+amp*3//4),(x+23,y)],4)
        elif kind in ("grin","laugh"):
            w = 28 if kind == "grin" else 25
            self.ellipse(x,y+3,w,12 if kind == "grin" else 17)
            if kind == "grin":
                self.rect(x-w+4,y-4,2*w-8,7,2,bg=True)
            else:
                self.ellipse(x,y+6,18,9,bg=True)
        elif kind in ("open","bigopen"):
            self.ring(x,y+2,10 if kind=="open" else 17,11 if kind=="open" else 17,4)
        elif kind == "smirk":
            self.poly([(x-19,y+6),(x-5,y+10),(x+10,y+6),(x+22,y-4)],4)
        elif kind == "zigzag":
            self.poly([(x-20,y+3),(x-11,y-3),(x-2,y+7),(x+8,y-2),(x+17,y+5)],4)
        elif kind == "wave":
            self.poly([(x-19,y+5),(x-10,y-4),(x,y+3),(x+10,y-4),(x+19,y+5)],3)
        elif kind == "grit":
            self.rect(x-21,y-3,42,16,4)
            self.line(x-17,y+5,x+17,y+5,2,bg=True)
            for i in (-10,0,10):
                self.line(x+i,y-1,x+i,y+11,2,bg=True)
        elif kind == "tongue":
            self.ellipse(x,y+2,24,11)
            self.rect(x+1,y+4,16,14,6)
            self.line(x+9,y+6,x+9,y+15,2,bg=True)
        elif kind == "roar":
            self.solid([(x-25,y-6),(x+25,y-6),(x+18,y+17),(x-18,y+17)],(x,y+4))
            self.triangle((x-19,y-4),(x-6,y-4),(x-12,y+6),bg=True)
            self.triangle((x+6,y-4),(x+19,y-4),(x+12,y+6),bg=True)
        elif kind == "sob":
            self.ellipse(x,y+4,18,15)
            self.ellipse(x,y+6,11,9,bg=True)
        elif kind == "robotbar":
            for i in range(7):
                self.rect(x-24+i*7,y,5,12,0)
        elif kind == "giggle":
            self.poly([(x-23,y-3),(x-12,y+12),(x+12,y+12),(x+23,y-3)],5)
            self.line(x-16,y+1,x+16,y+1,3)
        elif kind == "kiss":
            self.poly([(x-9,y-4),(x+4,y),(x-3,y+3),(x+5,y+7),(x-9,y+10)],4)
        else:
            raise ValueError(kind)

    def extra(self, kind, left, right):
        if kind == "none":
            return
        if kind in ("sparkles","stars","confetti"):
            self.star(15,18,8)
            self.star(145,17,8)
            if kind != "sparkles":
                self.star(21,84,7)
                self.star(139,85,7)
            if kind == "confetti":
                self.rect(12,54,5,9,1)
                self.rect(143,54,5,9,1)
        elif kind == "hearts":
            self.heart(18,82,8)
            self.heart(142,82,8)
        elif kind == "tears":
            for x in (left-13,right+13):
                self.ellipse(x,74,4,8)
                self.triangle((x-4,72),(x+4,72),(x,64))
        elif kind == "waterfall":
            for x in (left-13,right+13):
                self.rect(x-4,58,8,31,3)
                self.ellipse(x,92,5,3)
        elif kind == "sweat":
            self.ellipse(143,42,5,9)
            self.triangle((138,40),(148,40),(143,28))
        elif kind == "blush":
            for x in (left,right):
                for i in (-8,0,8):
                    self.line(x+i-3,68,x+i+2,74,2)
        elif kind == "question":
            self.poly([(73,9),(76,5),(85,5),(90,10),(85,15),(80,17),(80,20)],2)
            self.ellipse(80,24,2,2)
        elif kind == "exclaim":
            self.rect(78,4,4,13,2)
            self.ellipse(80,22,2,2)
        elif kind == "thought":
            self.ring(138,10,13,6,2)
            self.ellipse(126,20,3,3)
            self.ellipse(118,24,2,2)
        elif kind == "zzz":
            self.poly([(132,8),(145,8),(132,20),(145,20)],3)
            self.poly([(120,23),(128,23),(120,30),(128,30)],2)
        elif kind in ("steam","anger"):
            for x in (14,146):
                if kind == "steam":
                    self.poly([(x-5,68),(x+4,60),(x-4,52),(x+4,44)],3)
                else:
                    self.line(x-6,12,x+6,12,3)
                    self.line(x,6,x,18,3)
        elif kind == "sun":
            self.ring(143,13,6,6,2)
            for i in range(8):
                a=i*math.pi/4
                self.line(round(143+9*math.cos(a)),round(13+9*math.sin(a)),
                          round(143+12*math.cos(a)),round(13+12*math.sin(a)),2)
        elif kind == "target":
            self.ring(143,84,10,10,2)
            self.ring(143,84,5,5,1)
            self.ellipse(143,84,2,2)
        elif kind == "halo":
            self.ring(80,12,25,6,2)
        elif kind == "antenna":
            self.line(80,15,80,5,3)
            self.ellipse(80,5,4,4)
        elif kind == "pixels":
            for x,y,size in [(10,23,5),(140,23,7),(17,74,6),(140,77,4),(72,14,4),(90,7,3)]:
                self.rect(x,y,size,size,0)
        elif kind == "battery":
            self.rect(132,10,20,10,2)
            self.rect(134,12,16,6,1,bg=True)
            self.rect(134,12,4,6,1)
            self.rect(152,13,2,4,0)
        else:
            raise ValueError(kind)


def catalogue():
    entries = []
    seen = set()
    for row in RECIPES.splitlines():
        if not row or row.startswith("#"):
            continue
        name, category, left, right, mouth, brow, extra, gaze, motion = row.split("|")
        face = Face()
        face.eye(left,48,-1,GAZES[gaze])
        face.eye(right,112,1,GAZES[gaze])
        eye_count = len(face.commands)
        face.brow(brow,48,112)
        face.mouth(mouth)
        face.extra(extra,48,112)
        geometry = tuple(tuple(c) for c in face.commands)
        if geometry in seen:
            raise ValueError(f"Duplicate artwork: {name}")
        seen.add(geometry)
        blink = left in ("round","wide","small","square","ring","half","narrow","slant","angry","droop","diamond") and right in ("round","wide","small","square","ring","half","narrow","slant","angry","droop","diamond")
        entries.append([name,category,MOTIONS[motion],int(blink),eye_count,face.commands])
    assert len(entries) == 100 and len({e[0] for e in entries}) == 100
    return entries


def main():
    entries = catalogue()
    commands = []
    definitions = []
    for name, category, motion, blink, eye_count, geometry in entries:
        definitions.append(f'  {{"{name}", {len(commands)}, {len(geometry)}, {eye_count}, {motion}, {blink}}},')
        commands.extend(geometry)
    lines = ["// Generated by tools/generate_emotions.py. Do not edit.",
             "#ifndef DESK_XIAO_EMOTIONS_DATA_H", "#define DESK_XIAO_EMOTIONS_DATA_H", '#include "Emotions.h"',
             "static const FaceCommand FACE_COMMANDS[] PROGMEM = {"]
    lines += ["  {" + ",".join(map(str, cmd)) + "}," for cmd in commands]
    lines += ["};", "static const EmotionDefinition EMOTION_DEFINITIONS[] = {",
              *definitions, "};",
              'static_assert(sizeof(EMOTION_DEFINITIONS)/sizeof(EMOTION_DEFINITIONS[0]) == EMOTION_COUNT, "Emotion count mismatch");',
              "#endif", ""]
    (ROOT / "Firmware/Desk-XIAO/EmotionsData.h").write_text("\n".join(lines), encoding="utf-8")
    (ROOT / "web/emotions.json").write_text(json.dumps(entries, separators=(",", ":"))+"\n", encoding="utf-8")
    print(f"{len(entries)} unique faces, {len(commands)} vector commands ({len(commands)*7} bytes)")


if __name__ == "__main__":
    main()
