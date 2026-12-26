// Остров. Левая кнопка копает землю там, куда смотришь, правая насыпает.
// Цифры 1 2 3 4 красят землю под ногами. Повесь на ландшафт.
export let size = 2.5;
export let speed = 6;

function Update() {
    UI.Text(20, 44, "Левая кнопка: копать   Правая: насыпать   1 2 3 4: красить", 20);

    const cam = Camera.main;
    const hit = Physics.Raycast(cam.position, cam.forward, 60, "");
    if (hit && hit.gameObject.name == name) {
        const dig = Input.GetMouseButton(0) ? 1 : Input.GetMouseButton(1) ? -1 : 0;
        if (dig != 0) transform.Dig(hit.point, size, dig * speed * Time.deltaTime);
    }

    const player = GameObject.FindWithTag("Player");
    for (let i = 1; i <= 4; i++)
        if (Input.GetKey(String(i))) transform.PaintGround(player.position, 2, i);
}
