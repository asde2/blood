// Берёт предметы взглядом: E взять и отпустить, левая кнопка бросить, колесо: ближе и дальше. Повесь на игрока.
export let far = 4;
export let power = 14;
let held = null;
let dist = 2.5;

function Update() {
    const cam = Camera.main.transform;
    if (held == null) {
        const hit = Physics.Raycast(cam.position, cam.forward, far + gameObject.DistanceTo(cam.position));
        const can = hit && hit.gameObject.body == "Dynamic";
        if (can) UI.Marker(hit.gameObject, "E: взять");
        if (can && Input.GetKeyDown("e")) {
            held = hit.gameObject;
            dist = 2.5;
            Physics.IgnoreCollision(gameObject, held, true);
        }
        return;
    }
    dist = Mathf.Clamp(dist + Input.mouseWheel * 0.4, 1.5, far);
    const want = transform.position + Vector3.up * 0.6 + cam.forward * dist;
    held.rigidbody.velocity = Vector3.ClampMagnitude((want - held.position) * 12, 20);
    held.rigidbody.angularVelocity = Vector3.zero;
    if (Input.GetMouseButtonDown(0)) {
        const thing = held;
        Drop();
        thing.rigidbody.velocity = cam.forward * power;
    } else if (Input.GetKeyDown("e")) Drop();
}

function Drop() {
    Physics.IgnoreCollision(gameObject, held, false);
    held = null;
}
