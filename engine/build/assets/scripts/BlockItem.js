// Выпавший блок: лежит, крутится и летит к игроку. Создаёт его MinerPlayer.js.
export let key = "dirt";
let age = 0;

function Start() {
    rigidbody.velocity = new Vector3(Random.Range(-1.5, 1.5), 3, Random.Range(-1.5, 1.5));
}

function Update() {
    age += Time.deltaTime;
    if (age > 180) Destroy(gameObject);
    const player = GameObject.FindNearest("Player", gameObject, 2.2);
    if (!player || age < 0.4) return;
    // Притягивается и попадает в сумку.
    const way = player.position - transform.position;
    rigidbody.velocity = way.normalized * 9;
    if (way.magnitude > 1.2) return;
    if (player.GetComponent("MinerPlayer").Give(key, 1) > 0) return;
    Sound.Play("coin", 0.35, 1.5);
    Destroy(gameObject);
}
