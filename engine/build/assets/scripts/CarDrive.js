// Машина: газ, руль и тормоз. Физика: «Падает», в настройках включена «Машина», внутри лежат колёса.
// Проще всего: «+ Добавить», «Машина».
export let steer = 1;
export let camera = true;
let turn = 0;

function Update() {
    const gas = Input.GetAxis("Vertical");
    const fast = rigidbody.velocity.magnitude;
    // На скорости руль слабее, иначе машину закрутит.
    turn = Mathf.Damp(turn, Input.GetAxis("Horizontal") * steer * Mathf.Map(fast, 5, 40, 1, 0.35), 8);
    gameObject.Drive(gas, turn, 0, Input.GetKey("space") ? 1 : 0);
    if (Input.GetKeyDown("r")) {
        // Перевернулась: поставить на колёса.
        transform.position = transform.position + Vector3.up * 1.5;
        transform.eulerAngles = new Vector3(0, transform.eulerAngles.y, 0);
        rigidbody.velocity = Vector3.zero;
        rigidbody.angularVelocity = Vector3.zero;
    }
    UI.Text(20, 20, `${Mathf.Round(fast * 3.6)} км/ч`, 32);
    UI.Text(20, 62, "WASD: ехать, пробел: ручник, R: на колёса", 16);
}

function LateUpdate() {
    if (!camera || Camera.main == null) return;
    const cam = Camera.main.transform;
    const back = transform.forward;
    back.y = 0;
    const want = transform.position - back.normalized * 8 + Vector3.up * 3.2;
    cam.position = Vector3.Damp(cam.position, want, 5);
    cam.LookAt(transform.position + Vector3.up);
}
