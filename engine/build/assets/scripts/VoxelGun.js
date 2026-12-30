// Инструменты для вокселей. Повесь на игрока.
// Левая кнопка: выстрел. Правая: бросить ядро. G: бомба. E: построить. 1, 2, 3: размер дырки.
export let power = 0.35;
export let ballSpeed = 26;

let size = 1;
let cool = 0;

function Look() {
    const c = Camera.main.transform;
    return Physics.Raycast(c.position, c.forward, 80);
}

function Throw(name, scale, speed, color, material) {
    const c = Camera.main.transform;
    const b = GameObject.Create("Sphere", c.position + c.forward * 1.2, { name: name, scale: scale, color: color, body: "dynamic" });
    b.madeOf = material;
    b.velocity = c.forward * speed;
    Destroy(b, 20);
    return b;
}

function Update() {
    for (let n = 1; n <= 3; n++) if (Input.GetKeyDown(String(n))) size = n;
    cool -= Time.deltaTime;
    if (Input.GetMouseButton(0) && cool <= 0) {
        cool = 0.12;
        const hit = Look();
        if (hit) {
            const thing = hit.gameObject;
            if (thing.isVoxels) thing.Dig(hit.point - hit.normal * 0.05, power * size, Camera.main.transform.forward * 6);
            else if (thing.velocity) thing.AddForce(Camera.main.transform.forward * 0.5);
        }
    }
    if (Input.GetMouseButtonDown(1)) Throw("Ядро", 0.6, ballSpeed, new Color(0.25, 0.26, 0.28), "metal");
    if (Input.GetKeyDown("g")) {
        const bomb = Throw("Бомба", 0.35, 14, new Color(0.1, 0.1, 0.1), "rubber");
        setTimeout(() => {
            Physics.Explode(bomb.transform.position, 5, 14);
            Camera.main.Shake(0.4, 0.5);
            Destroy(bomb);
        }, 1600);
    }
    if (Input.GetKeyDown("e")) {
        const hit = Look();
        if (hit && hit.gameObject.isVoxels) hit.gameObject.AddVoxels(hit.point + hit.normal * 0.1, 0.2, new Color(0.85, 0.6, 0.2), "wood");
    }
    UI.Text(Screen.width / 2 - 5, Screen.height / 2 - 14, "+", 24);
    UI.Text(20, Screen.height - 40, "Левая: выстрел   Правая: ядро   G: бомба   E: построить   1 2 3: размер", 18);
}
