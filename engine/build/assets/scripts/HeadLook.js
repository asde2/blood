// Модель поворачивает голову к игроку, а руку тянет к вещи рядом. Повесь на модель с костями.
export let head = "head";
export let hand = "";
export let sees = 8;
export let thing;

function Update() {
    const player = GameObject.FindNearest("Player", gameObject, sees);
    if (player != null && gameObject.CanSee(player, 200, sees)) gameObject.LookBone(head, player.position + Vector3.up * 0.6);
    else gameObject.LookBone(head, null);
    if (hand != "" && thing != null) gameObject.Reach(hand, gameObject.DistanceTo(thing) < 1.8 ? thing.position : null);
}
