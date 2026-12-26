// Дверь уезжает вверх, когда подходит Player, у которого хватает ключей.
export let needKeys = 1;
export let near = 3;
let home = new Vector3(0, 0, 0);
let open = false;

function Start() {
    home = transform.position;
}

function Update() {
    const player = GameObject.FindWithTag("Player");
    if (!open && player != null && Vector3.Distance(player.position, home + Vector3.down) < near && player.keys >= needKeys) {
        open = true;
        Sound.Play("door");
    }
    if (open)
        transform.position = Vector3.MoveTowards(transform.position, home + Vector3.up * transform.localScale.y * 0.96, 2.5 * Time.deltaTime);
}
