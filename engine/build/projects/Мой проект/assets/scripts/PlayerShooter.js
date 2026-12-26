// Игрок от первого лица: ходит и стреляет лучом. Физика: «Ходит».
// Камере дай скрипт CameraEyes.js, а в её поле target перетащи этот объект. Тень своего тела видна.
export let speed = 5;
export let jump = 1.3;
export let damage = 1;
let next = 0;
let points = 0;

function Update() {
    const cam = Camera.main.transform;
    let dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    const run = Input.GetKey("left shift") ? 1.7 : 1;
    if (dir.magnitude > 0.1) Move(dir.normalized * speed * run);
    if (Input.GetKeyDown("space")) Jump(jump);
    CrossFade(dir.magnitude > 0.1 ? "Run" : "Idle", 0.15);

    // Тело смотрит туда же, куда камера.
    const look = cam.forward;
    look.y = 0;
    if (look.magnitude > 0.1) transform.LookAt(transform.position + look);

    if (Time.timeScale > 0 && Input.GetMouseButton(0) && Time.time > next) Shoot(cam);

    UI.Text(Screen.width / 2 - 5, Screen.height / 2 - 14, "+", 24);
    UI.Text(20, 20, `Очки: ${points}`, 26);
    UI.Text(20, 54, Input.gamepad ? "Стики: идти и смотреть, RT: стрелять, Start: меню" : "WASD, мышь, левая кнопка: стрелять, Esc: меню", 16);
}

function Shoot(cam) {
    next = Time.time + 0.16;
    cam.Shake(0.25, 0.15);
    const hit = Physics.Raycast(cam.position, cam.forward, 100);
    if (!hit) return;
    Effects.Play("Искры", hit.point, 0.6);
    if (hit.gameObject.tag == "Enemy") {
        // Куда попали, говорит хитбокс: «Голова», «Тело» или «Ноги».
        const power = hit.hitbox == "Голова" ? damage * 3 : damage;
        points += hit.hitbox == "Голова" ? 30 : 10;
        hit.gameObject.TakeHit(power, hit.hitbox);
    } else if (hit.gameObject.tag == "Crate") {
        hit.gameObject.rigidbody.AddForce(cam.forward * 4);
    }
}
