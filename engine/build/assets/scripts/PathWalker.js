// Ходит по кругу между точками. Точки: дети группы с именем из path.
// Физика: «Ходит», модель robot.glb.
export let path = "Путь";
export let speed = 1.6;
export let wait = 1.5;

let points = [];
let next = 0;
let left = 0;

function Start() {
    const group = GameObject.Find(path);
    if (group == null) return;
    for (const p of group.transform) points.push(p.position);
}

function Update() {
    if (points.length == 0) return;
    const way = points[next] - transform.position;
    way.y = 0;

    if (left > 0) {
        left -= Time.deltaTime;
        CrossFade("Idle", 0.25);
        return;
    }
    if (way.magnitude < 0.2) {
        next = (next + 1) % points.length;
        left = wait;
        return;
    }
    transform.LookAt(transform.position + way);
    Move(way.normalized * speed);
    CrossFade("Walk", 0.25);
}
