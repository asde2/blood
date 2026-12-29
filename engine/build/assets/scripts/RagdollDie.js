// Когда здоровье кончается, модель с костями падает, как тряпичная кукла. Повесь рядом с Health.js или зови Die().
export let push = 6;
export let away = 8;

function Die() {
    const body = Instantiate(gameObject.name, transform.position);
    if (body == null) return;
    body.eulerAngles = transform.eulerAngles;
    body.tag = "Untagged";
    body.Ragdoll();
    const player = GameObject.FindNearest("Player", transform.position);
    if (player != null) body.Knock(player, push, 0.5);
    Destroy(body, away);
}
