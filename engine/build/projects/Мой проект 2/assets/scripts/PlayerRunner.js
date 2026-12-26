// Игрок для догонялок: WASD или левый стик, бег: Shift, прыжок: пробел или A.
// Физика: «Ходит». Камера: режим «Следует», за кем: этот объект.
export let speed = 3;
export let jump = 1.3;
export let health = 3;
export let coins = 0;
let safeUntil = 0;
let warnUntil = 0;
let total = 0;

function Start() {
    total = GameObject.FindGameObjectsWithTag("Coin").length;
    // Преследователь говорит, что увидел игрока.
    Events.On("заметили", () => { warnUntil = Time.time + 1.5; });
}

function Update() {
    const cam = Camera.main.transform;
    let dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    const run = Input.GetKey("left shift");
    const moves = dir.magnitude > 0.1;
    if (moves) {
        dir = dir.normalized;
        transform.LookAt(transform.position + dir);
        Move(dir * (run ? speed * 1.8 : speed));
    }
    if (Input.GetKeyDown("space")) Jump(jump);
    CrossFade(moves ? (run ? "Run" : "Walk") : "Idle", 0.2);

    UI.Text(20, 20, `Жизни: ${health}   Монеты: ${coins} из ${total}`, 24);
    UI.Text(20, 52, Input.gamepad ? "Левый стик, нажать его: бег, A: прыжок. Красная кнопка открывает дверь" : "WASD, Shift: бег, пробел: прыжок. Красная кнопка открывает дверь", 16);
    if (Time.time < warnUntil) UI.Text(Screen.width / 2 - 60, 90, "Заметили!", 32, new Vector3(1, 0.4, 0.3));
    if (total > 0 && coins == total) UI.Text(Screen.width / 2 - 120, Screen.height / 2, "Все монеты собраны!", 32);
}

function Hurt() {
    if (Time.time < safeUntil) return;
    safeUntil = Time.time + 1.5;
    health--;
    Sound.Play("hurt");
    transform.Shake(0.5, 0.3);
    Input.Vibrate(0.8, 0.3);
    if (health <= 0) Game.Restart();
}
