# Python. Кубик летает по кругу и считает, сколько раз его коснулись.
import math

radius = 0.6
speed = 2.0
_home = None
_touches = 0


def start():
    global _home
    _home = transform.position


def update():
    a = Time.time * speed
    transform.position = _home + Vector3(math.cos(a) * radius, 0, math.sin(a) * radius)


def on_trigger_enter(other):
    global _touches
    if not other.CompareTag("Player"):
        return
    _touches += 1
    Events.Emit("привет", f"Python, касаний: {_touches}")
