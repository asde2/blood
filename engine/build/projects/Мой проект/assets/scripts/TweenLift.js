// Платформа ездит туда и обратно одной строкой. Возит на себе тех, кто стоит.
export let height = 2.5;
export let seconds = 2.5;

function Start() {
    Tween.PingPong(Tween.Move(gameObject, transform.position + Vector3.up * height, seconds));
}
