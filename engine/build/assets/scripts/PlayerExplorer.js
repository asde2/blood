// Путешественник: ходит, бегает, прыгает дважды, делает рывок, плавает и лазает по лестницам. Физика: «Ходит».
// Камере дай скрипт CameraBehind.js, а в её поле target перетащи этот объект.
export let speed = 5;
export let jump = 1.4;
export let dash = 14;
export let animate = true;
let jumps = 0;
let strength = 1;

function Update() {
    const cam = Camera.main.transform;
    let dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    if (dir.magnitude > 1) dir = dir.normalized;
    const run = Input.GetKey("left shift") && strength > 0 && dir.magnitude > 0.1;
    strength = Mathf.Clamp01(strength + (run ? -0.25 : 0.35) * Time.deltaTime);

    Move(dir * speed * (run ? 1.7 : 1));
    if (dir.magnitude > 0.1) gameObject.LookTowards(transform.position + dir, 720);

    if (gameObject.isGrounded || gameObject.inWater) jumps = 0;
    if (Input.GetKeyDown("space") && jumps < 2) {
        // Второй прыжок в воздухе немного ниже.
        Jump(jumps == 0 ? jump : jump * 0.8);
        jumps++;
    }
    if (Input.GetKeyDown("left ctrl") && Time.Ready("рывок", 1)) {
        const way = dir.magnitude > 0.1 ? dir : transform.forward;
        rigidbody.velocity = way * dash + Vector3.up * 2;
        Camera.main.Zoom(75, 0.1);
        setTimeout(() => Camera.main.Zoom(60, 0.3), 200);
    }
    if (!animate) {
        // Куб без анимаций просто едет.
    } else if (gameObject.isClimbing || !gameObject.isGrounded && !gameObject.inWater) CrossFade("Jump", 0.1);
    else CrossFade(dir.magnitude > 0.1 ? (run ? "Run" : "Walk") : "Idle", 0.15);

    if (strength < 1) UI.Circle(Screen.width / 2 + 60, Screen.height / 2, 16, strength, Color.green, 5);
    if (gameObject.underWater > 0.95) UI.Text(20, 20, "Пробел: всплыть", 20);
}
