// Крюк-кошка: правая кнопка мыши цепляет за то, куда смотришь, и тянет. Повесь вторым скриптом на игрока.
export let far = 35;
export let power = 26;
let hook = null;

function Update() {
    const cam = Camera.main.transform;
    if (Input.GetMouseButtonDown(1)) {
        const hit = Physics.Raycast(cam.position, cam.forward, far);
        if (hit && hit.gameObject != gameObject) {
            hook = hit.point;
            Effects.Play("Искры", hook, 0.4);
            Sound.Play("door", 0.4, 2);
        }
    }
    if (hook == null) return;
    const way = hook - transform.position;
    if (!Input.GetMouseButton(1) || way.magnitude < 1.5) {
        hook = null;
        return;
    }
    Debug.DrawLine(transform.position + Vector3.up * 0.3, hook, new Color(0.7, 0.6, 0.4));
    let v = rigidbody.velocity + way.normalized * power * Time.deltaTime + Vector3.up * 16 * Time.deltaTime;
    rigidbody.velocity = Vector3.ClampMagnitude(v, 20);
}
