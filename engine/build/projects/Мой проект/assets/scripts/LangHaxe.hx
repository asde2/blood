// Haxe. Кубик качается, а в темпе его задаёт список.
class LangHaxe extends Script {
    public var angle:Float = 30;
    var tempo:Array<Float> = [1, 2, 4];
    var now = 0;

    function update() {
        transform.eulerAngles = new Vector3(0, 0, Math.sin(Time.time * tempo[now]) * angle);
    }

    function onTriggerEnter(other:GameObject) {
        if (!other.CompareTag("Player")) return;
        now = (now + 1) % tempo.length;
        var word = switch (now) {
            case 0: "медленно";
            case 1: "средне";
            default: "быстро";
        }
        Events.Emit("привет", 'Haxe, качаюсь $word');
    }
}
