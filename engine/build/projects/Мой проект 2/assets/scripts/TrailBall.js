// Летает по кругу. След за ним включён в редакторе: справа, «След».
export let radius = 3;
export let speed = 2.5;
let center = null;

function Start() {
    center = transform.position;
}

function Update() {
    const a = Time.time * speed;
    transform.position = center + new Vector3(Math.cos(a) * radius, Math.sin(a * 2) * 0.6, Math.sin(a) * 1.6);
}
