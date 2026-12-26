// Pascal. Кубик ездит вверх и вниз, как лифт.
public
var
  Speed: Single = 1.2;
private
var
  Home: Vector3;
  Up: Boolean = True;

procedure Start;
begin
  Home := transform.position;
end;

procedure Update;
var
  Step: Single;
begin
  Step := Speed * Time.deltaTime;
  if not Up then Step := -Step;
  transform.position := transform.position + Vector3(0, Step, 0);
  if transform.position.y > Home.y + 1 then Up := False;
  if transform.position.y < Home.y then Up := True;
end;

procedure OnTriggerEnter(other: GameObject);
begin
  if other.CompareTag('Player') then
    Events.Emit('привет', Format('Pascal, высота %.1f', [transform.position.y]));
end;
