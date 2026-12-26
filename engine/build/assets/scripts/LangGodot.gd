# GDScript, как в Godot. Кубик качается из стороны в сторону.
@export var angle := 25.0
@export var speed := 3.0


func _process(delta):
    rotation.z = sin(Time.time * speed) * angle


func _on_body_entered(body):
    if body.tag == "Player":
        Events.Emit("привет", "GDScript, наклон %d" % round(rotation.z))
