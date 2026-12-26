// Rust. Кубик крутится то быстро, то медленно.
pub let fastest: f32 = 300.0;
let mut speed: f32 = 0.0;

fn update(dt: f32) {
    speed = match (Time::time as i32) % 4 {
        0 => fastest,
        1 | 2 => fastest * 0.3,
        _ => 0.0,
    };
    transform.Rotate(0.0, speed * dt, 0.0);
}

fn on_trigger_enter(other: GameObject) {
    if other.CompareTag("Player") {
        Events::Emit("привет", format!("Rust, скорость {:.0}", speed));
    }
}
