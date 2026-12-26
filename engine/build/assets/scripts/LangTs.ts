// TypeScript. То же, что JavaScript, но с типами. Меняет цвет по кругу.
interface Paint { color: Color; name: string }

export let seconds: number = 1.5;
const paints: Paint[] = [
    { color: Color.red, name: "красный" },
    { color: Color.green, name: "зелёный" },
    { color: Color.blue, name: "синий" },
];
let now: number = 0;

function Start(): void {
    Next();
}

function Next(): void {
    const paint: Paint = paints[now % paints.length];
    now++;
    Tween.Color(gameObject, paint.color, seconds, "linear", Next);
}

function OnTriggerEnter(other: GameObject): void {
    if (other.CompareTag("Player")) Events.Emit("привет", `TypeScript, цвет ${paints[now % paints.length].name}`);
}
