// Крутит объект.
public float speed = 90;

void Update()
{
    transform.Rotate(0, speed * Time.deltaTime, 0);
}
