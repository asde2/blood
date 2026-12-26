// JavaScript. Кубик крутится, а если его коснуться, подпрыгивает.
export let speed = 60;
let busy = false;

function Update() {
    transform.Rotate(0, speed * Time.deltaTime, 0);
}

function OnTriggerEnter(other) {
    if (busy || !other.CompareTag("Player")) return;
    busy = true;
    const home = transform.position;
    Tween.Move(gameObject, home + Vector3.up * 1.5, 0.3, "out", () => {
        Tween.Move(gameObject, home, 0.4, "bounce", () => { busy = false; });
    });
    Events.Emit("привет", "JavaScript");
}
