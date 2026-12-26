// C#, как в Unity. Кубик прыгает.
public class LangCSharp : MonoBehaviour
{
    public float height = 1f;
    public float speed = 2.5f;
    private Vector3 home;

    void Start()
    {
        home = transform.position;
    }

    void Update()
    {
        transform.position = home + Vector3.up * Mathf.Abs(Mathf.Sin(Time.time * speed)) * height;
    }

    void OnTriggerEnter(Collider other)
    {
        if (other.CompareTag("Player")) Events.Emit("привет", "C#, высота " + transform.position.y.ToString());
    }
}
