// Игрок с винтовкой: прицел, отдача, следы пуль, перезарядка на R, правая кнопка приближает. Физика: «Ходит».
// Камере дай скрипт CameraEyes.js, а в её поле target перетащи этот объект.
export let speed = 5;
export let damage = 10;
export let clip = 30;
export let rate = 0.1;
let ammo = 30;
let wide = 0;
let loading = false;

function Start() {
    ammo = clip;
}

function Update() {
    const cam = Camera.main.transform;
    let dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    const aim = Input.GetMouseButton(1);
    Move(dir * speed * (aim ? 0.5 : Input.GetKey("left shift") ? 1.6 : 1));
    if (Input.GetKeyDown("space")) Jump(1.3);
    if (Input.GetMouseButtonDown(1)) Camera.main.Zoom(32, 0.15);
    if (Input.GetMouseButtonUp(1)) Camera.main.Zoom(70, 0.15);

    wide = Mathf.Damp(wide, dir.magnitude * 6, 8);
    if (Input.GetKeyDown("r") && ammo < clip && !loading) Reload();
    if (Input.GetMouseButton(0) && !loading && Time.timeScale > 0) {
        if (ammo <= 0) Reload();
        else if (Time.Ready("выстрел", rate)) Shoot(cam, aim);
    }
    UI.Crosshair(8, Color.white, 3 + wide * (aim ? 0.5 : 2));
    UI.Text(Screen.width - 150, Screen.height - 90, loading ? "Перезарядка" : `${ammo} / ${clip}`, 28);
}

function Shoot(cam, aim) {
    ammo--;
    const spread = (0.003 + wide * 0.004) * (aim ? 0.3 : 1);
    wide += 1.6;
    cam.Shake(0.2, 0.1);
    Sound.Play("hit", 0.35, Random.Range(1.6, 1.8));
    const way = cam.forward + Random.insideUnitSphere * spread;
    const hit = Physics.Raycast(cam.position, way, 200);
    if (!hit) return;
    Effects.Play("Искры", hit.point, 0.4);
    const much = hit.hitbox == "Голова" ? damage * 3 : damage;
    // Кто умеет получать урон, получит его; на остальном останется след.
    if (!hit.gameObject.SendMessage("TakeHit", much)) Decal.Put("decal_hole.png", hit.point, hit.normal, 0.18, 30);
    if (hit.gameObject.body == "Dynamic") hit.gameObject.AddForceAtPosition(way * 4, hit.point);
}

function Reload() {
    loading = true;
    Sound.Play("door", 0.4, 1.8);
    setTimeout(() => { ammo = clip; loading = false; }, 1300);
}
