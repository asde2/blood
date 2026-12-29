// Ранец: держи пробел в воздухе, чтобы лететь. Топливо копится на земле. Повесь вторым скриптом на игрока.
export let power = 32;
export let fuel = 2.5;
let left = 2.5;
let fire = 0;

function Start() {
    left = fuel;
}

function Update() {
    const fly = Input.GetKey("space") && !gameObject.isGrounded && left > 0;
    if (fly) {
        left -= Time.deltaTime;
        const v = rigidbody.velocity;
        v.y = Mathf.Min(v.y + power * Time.deltaTime, 7);
        rigidbody.velocity = v;
        if (fire == 0) fire = Effects.Play("Огонь", gameObject, 0.5);
    } else if (fire != 0) {
        Effects.Stop(fire);
        fire = 0;
    }
    if (gameObject.isGrounded) left = Mathf.MoveTowards(left, fuel, Time.deltaTime * 1.5);
    if (left < fuel) UI.Bar(20, Screen.height - 84, 240, 14, left / fuel, Color.orange);
}
