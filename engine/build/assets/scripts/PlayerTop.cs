// Ходьба в 2D с видом сверху. Физика объекта: «Ходит». WASD.
// Кадры ходьбы листаются, пока он идёт: первый и последний кадр в листе.
public float speed = 4;
public int firstFrame = 0;
public int lastFrame = 3;

void Update()
{
    Vector3 dir = new Vector3(Input.GetAxis("Horizontal"), Input.GetAxis("Vertical"), 0);
    if (dir.magnitude > 0.1f)
    {
        Move(dir.normalized * speed);
        if (dir.x != 0) transform.flipX = dir.x < 0;
        PlayFrames(firstFrame, lastFrame, 8);
    }
    else
    {
        PlayFrames(firstFrame, firstFrame, 1);
    }
}
