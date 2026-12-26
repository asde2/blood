// Ходьба в 3D. Физика объекта: «Ходит». WASD, пробел, Shift: бег.
// Камере дай скрипт CameraBehind.js или CameraEyes.js, а в её поле target перетащи этот объект.
export let speed = 5;
export let jump = 1.5;
export let health = 3;
export let coins = 0;
export let keys = 0;
let home = new Vector3(0, 0, 0);
let safe = 0;

function Start() {
    home = transform.position;
}

function Update() {
    const cam = Camera.main.transform;
    let dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    if (dir.magnitude > 0.1) {
        dir = dir.normalized;
        transform.LookAt(transform.position + dir);
        const run = Input.GetKey(KeyCode.LeftShift) ? 1.6 : 1;
        Move(dir * speed * run);
    }
    if (Input.GetKeyDown(KeyCode.Space)) Jump(jump);

    if (transform.position.y < -10) {
        transform.position = home;
        rigidbody.velocity = Vector3.zero;
        Hurt();
    }
    UI.Text(20, 20, `Жизни: ${health}   Монеты: ${coins}   Ключи: ${keys}`);
}

function Hurt() {
    if (Time.time < safe) return;
    safe = Time.time + 1.3;
    health--;
    Sound.Play("hurt");
    if (health <= 0) Game.Restart();
}
