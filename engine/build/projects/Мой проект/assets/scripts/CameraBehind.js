// Камера за спиной. Повесь на камеру и перетащи игрока в поле target.
// Мышь или правый стик крутят камеру, стены она обходит. Всё можно поменять прямо здесь.
export let target = null;
export let distance = 5;
export let shoulder = 0;      // вбок: 0.7 камера над плечом
export let sensitivity = 1;

let yaw = 0;
let pitch = -14;

function Start() {
    if (target) yaw = target.eulerAngles.y;
    Cursor.lockState = CursorLockMode.Locked;
}

function LateUpdate() {
    if (!target) return;
    // Пока видна мышь (меню), камера стоит.
    if (!Cursor.visible) {
        yaw -= Input.GetAxis("Mouse X") * 1.43 * sensitivity;
        pitch = Mathf.Clamp(pitch + Input.GetAxis("Mouse Y") * 1.43 * sensitivity, -85, 28);
    }
    // Кто играет стрелками, тому мышь не досталась: камера сама заходит за спину.
    if (Input.device == "arrows") GoBehind();

    transform.eulerAngles = new Vector3(pitch, yaw, 0);
    const from = target.position + Vector3.up * target.height * 0.41;
    const to = from + transform.right * shoulder - transform.forward * distance;
    const free = Physics.FreeDistance(from, to, 0.2, target);
    transform.position = Vector3.MoveTowards(from, to, free);
}

function GoBehind() {
    const v = target.velocity;
    if (v.x * v.x + v.z * v.z < 0.5) return;
    const d = Mathf.DeltaAngle(yaw, Mathf.Atan2(-v.x, -v.z) * Mathf.Rad2Deg);
    if (Mathf.Abs(d) < 137) yaw += d * Mathf.Min(1.4 * Time.deltaTime, 1);
}
