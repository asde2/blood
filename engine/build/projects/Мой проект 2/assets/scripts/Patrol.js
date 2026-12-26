// Ездит туда и обратно: из начала на (x, y, z) и назад.
// Годится для платформ: они везут тех, кто на них стоит.
export let x = 4;
export let y = 0;
export let z = 0;
export let speed = 2;
let home = new Vector3(0, 0, 0);

function Start() {
    home = transform.position;
}

function Update() {
    const way = new Vector3(x, y, z);
    const part = 0.5 - 0.5 * Math.cos(Time.time * speed * Math.PI / Math.max(way.magnitude, 0.1));
    transform.position = home + way * part;
}
