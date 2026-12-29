// Мина: пищит, когда игрок рядом, и взрывается. Физика: «Сквозной».
export let sees = 3;
export let radius = 5;
export let damage = 40;
let time = -1;

function Update() {
    if (time < 0) {
        if (GameObject.FindNearest("Player", gameObject, sees) != null) time = 1;
        return;
    }
    time -= Time.deltaTime;
    if (Time.Ready("писк", Mathf.Max(time * 0.3, 0.07))) {
        Sound.PlayAt("coin", transform.position, 15, 0.5, 2);
        gameObject.color = gameObject.color.g > 0.5 ? Color.red : Color.white;
    }
    if (time > 0) return;
    const p = transform.position;
    Effects.Play("Взрыв", p);
    Sound.PlayAt("hit", p, 50);
    Decal.Put("decal_burn.png", p, Vector3.up, 2.5, 60);
    for (const other of Physics.OverlapSphere(p, radius)) if (other != gameObject) other.SendMessage("TakeHit", damage);
    Physics.Explode(p, radius, 12);
    Destroy(gameObject);
}
