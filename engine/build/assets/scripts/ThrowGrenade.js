// Игрок бросает гранаты: держи G, увидишь путь, отпусти: полетит. Повесь вторым скриптом на игрока.
export let count = 5;
export let speed = 14;
export let radius = 5;
export let damage = 60;

function Update() {
    UI.Text(Screen.width - 150, Screen.height - 50, `Гранаты: ${count}`, 20);
    if (count <= 0) return;
    const cam = Camera.main.transform;
    const from = transform.position + Vector3.up * 0.8;
    const fly = cam.forward * speed + Vector3.up * 3;
    if (Input.GetKey("g")) {
        const path = Physics.Trajectory(from, fly, 1.6, 20);
        for (let i = 1; i < path.length; i++) Debug.DrawLine(path[i - 1], path[i], Color.orange);
    }
    if (Input.GetKeyUp("g")) {
        count--;
        const g = GameObject.Create("Sphere", from + cam.forward * 0.8, { scale: 0.3, color: new Color(0.15, 0.3, 0.15), body: "Dynamic" });
        g.rigidbody.velocity = fly;
        setTimeout(() => Blow(g), 1800);
    }
}

function Blow(g) {
    if (g == null) return;
    const p = g.position;
    Effects.Play("Взрыв", p, 1.2);
    Sound.PlayAt("hit", p, 60);
    for (const other of Physics.OverlapSphere(p, radius)) {
        if (other == g || other == gameObject) continue;
        other.SendMessage("TakeHit", Mathf.Round(Mathf.Map(other.DistanceTo(p), 0, radius, damage, damage * 0.2)));
    }
    Physics.Explode(p, radius, 12);
    Screen.Shake(1, 0.4);
    Destroy(g);
}
