// Плита: пока на ней кто-то стоит или лежит груз, событие включено. Физика: «Сквозной».
// Дверь с EventDoor.js и тем же словом откроется.
export let event = "дверь";
let on = 0;
let start;

function Start() {
    start = transform.position;
}

function OnTriggerEnter(other) {
    if (other.tag == "Untagged" && other.mass == 0) return;
    on++;
    if (on != 1) return;
    Tween.Move(gameObject, start + Vector3.down * 0.08, 0.15);
    Sound.PlayAt("door", start, 15, 0.6, 1.5);
    Events.Emit(event, true);
}

function OnTriggerExit(other) {
    if (other.tag == "Untagged" && other.mass == 0) return;
    on = Mathf.Max(on - 1, 0);
    if (on != 0) return;
    Tween.Move(gameObject, start, 0.3);
    Events.Emit(event, false);
}
