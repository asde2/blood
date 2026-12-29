// Рычаг: подойди и нажми E. Переключает событие, его слышит EventDoor.js.
export let event = "дверь";
export let key = "e";
let on = false;

function Update() {
    const player = GameObject.FindNearest("Player", gameObject, 2.5);
    if (player == null) return;
    UI.Marker(gameObject, `${key.toUpperCase()}: ${on ? "выключить" : "включить"}`);
    if (!Input.GetKeyDown(key)) return;
    on = !on;
    Tween.Rotate(gameObject, new Vector3(0, transform.eulerAngles.y, on ? -40 : 40), 0.25, "outBack");
    Sound.PlayAt("door", transform.position, 15, 0.7, 1.4);
    Events.Emit(event, on);
}
