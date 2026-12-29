// Пушка: видит игрока, поворачивается к нему и стреляет лучом.
export let sees = 18;
export let turns = 120;
export let every = 0.6;
export let damage = 5;

function Update() {
    const player = GameObject.FindNearest("Player", gameObject, sees);
    if (player == null || !gameObject.CanSee(player, 360, sees)) return;
    const ready = gameObject.LookTowards(player, turns);
    if (!ready || !Time.Ready("выстрел", every)) return;
    const from = transform.position;
    const to = player.position + Random.insideUnitSphere * 0.4;
    Debug.DrawLine(from, to, Color.yellow, 0.06);
    Sound.PlayAt("jump", from, 25, 0.5);
    const hit = Physics.Raycast(from + transform.forward, to - from, sees);
    if (!hit) return;
    Effects.Play("Искры", hit.point, 0.4);
    if (hit.gameObject.tag == "Player") hit.gameObject.SendMessage("TakeHit", damage);
    else Decal.Put("decal_hole.png", hit.point, hit.normal, 0.25, 20);
}
