// Java. Кубик по очереди поворачивается на 90 градусов.
public class LangJava extends Script {
    public float pause = 1.0f;
    private float next = 0;
    private int turns = 0;

    void update() {
        if (Time.time < next) return;
        next = Time.time + pause;
        turns++;
        Tween.Rotate(gameObject, new Vector3(0, turns * 90, 0), pause * 0.6f, "back");
    }

    void onTriggerEnter(GameObject other) {
        if (other.CompareTag("Player")) Events.Emit("привет", "Java, поворотов " + turns);
    }
}
