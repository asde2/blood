// Камера от первого лица. Повесь на камеру и перетащи игрока в поле target.
// Мышь или правый стик крутят камеру. Всё можно поменять прямо здесь.
export let target = null;
export let sensitivity = 1;
export let highest = 85;

let yaw = 0;
let pitch = 0;

function Start() {
    if (target) yaw = target.eulerAngles.y;
    Cursor.lockState = CursorLockMode.Locked;
    // Себя не видно, но тень остаётся.
    transform.eyesOf = target;
}

function LateUpdate() {
    if (!target) return;
    // Пока видна мышь (меню), камера стоит.
    if (!Cursor.visible) {
        yaw -= Input.GetAxis("Mouse X") * 1.43 * sensitivity;
        pitch = Mathf.Clamp(pitch + Input.GetAxis("Mouse Y") * 1.43 * sensitivity, -highest, highest);
    }
    transform.position = target.position + Vector3.up * target.height * 0.41;
    transform.eulerAngles = new Vector3(pitch, yaw, 0);
}
