// Притягивает к игроку монеты и вещи с этой меткой. Повесь вторым скриптом на игрока.
export let what = "Coin";
export let radius = 5;
export let speed = 10;

function Update() {
    for (const thing of GameObject.FindInRange(what, transform.position, radius)) {
        const near = 1 - gameObject.DistanceTo(thing) / radius;
        thing.position = Vector3.MoveTowards(thing.position, transform.position, speed * (0.2 + near) * Time.deltaTime);
    }
}
