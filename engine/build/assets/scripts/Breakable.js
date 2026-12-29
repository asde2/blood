// Ящик, ваза или стекло: разбивается от удара или урона, внутри может быть вещь.
export let hardness = 7;
export let pieces = 14;
export let drop = "";
export let chance = 0.5;
let over = false;

function OnImpact(other, speed) {
    if (speed > hardness) Break(speed * 0.4);
}

function TakeHit(much) {
    Break(4);
}

function Break(power) {
    if (over) return;
    over = true;
    if (drop != "" && Random.Chance(chance)) Instantiate(drop, transform.position);
    Sound.PlayAt("hit", transform.position, 25, 0.7, 1.3);
    gameObject.Shatter(pieces, power);
}
