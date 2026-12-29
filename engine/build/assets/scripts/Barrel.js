// Бочка: взрывается от сильного удара, пули или другого взрыва. Физика: «Падает».
export let hardness = 9;
export let radius = 6;
export let power = 14;
export let damage = 5;
let over = false;

function OnImpact(other, speed) {
    if (speed > hardness) TakeHit(1);
}

// Эту функцию зовут пули и другие бочки.
function TakeHit(much) {
    if (over) return;
    over = true;
    // Чуть позже, чтобы бочки рядом взрывались одна за другой.
    Invoke("Blow", Random.Range(0.05, 0.2));
}

function Blow() {
    const place = transform.position;
    Effects.Play("Взрыв", place, 1.4);
    Sound.PlayAt("hit", place, 60);
    Decal.Put("decal_burn.png", place, Vector3.up, radius * 0.6, 60);
    for (const other of Physics.OverlapSphere(place, radius)) {
        if (other != gameObject) other.SendMessage("TakeHit", damage);
    }
    Physics.Explode(place, radius, power);
    Screen.Shake(1.2, 0.5);
    Destroy(gameObject);
}
