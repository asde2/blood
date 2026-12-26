// Ходьба в 3D с анимациями модели. Физика объекта: «Ходит», модель: robot.glb.
// WASD, пробел, Shift: бег, F: помахать.
export let speed = 3;
export let jump = 1.2;
export let coins = 0;

function Update() {
    const cam = Camera.main.transform;
    let dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    const moving = dir.magnitude > 0.1;
    const run = Input.GetKey(KeyCode.LeftShift);

    if (moving) {
        dir = dir.normalized;
        transform.LookAt(transform.position + dir);
        Move(dir * (run ? speed * 2 : speed));
    }
    if (Input.GetKeyDown(KeyCode.Space)) Jump(jump);
    if (Input.GetKeyDown(KeyCode.F)) PlayOnce("Wave", 0.2);

    // Помахать можно только стоя: шаг прерывает.
    if (!transform.isGrounded) CrossFade("Jump", 0.1);
    else if (moving) CrossFade(run ? "Run" : "Walk", 0.2);
    else if (transform.currentAnimation != "Wave") CrossFade("Idle", 0.25);

    if (Input.device == "arrows") UI.Text(20, 20, "Стрелки: идти   Правый Shift: бежать   Правый Ctrl: прыжок   Enter: сундук");
    else if (Input.gamepad) UI.Text(20, 20, "Левый стик: идти   A: прыжок");
    else UI.Text(20, 20, "WASD: идти   Shift: бежать   Пробел: прыжок   F: помахать   E: сундук");
}
