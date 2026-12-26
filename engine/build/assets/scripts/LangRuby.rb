# Ruby. Кубик трясётся, когда его коснулись.
$power = 0.15
$words = %w[ой ай ух]

def start
  @home = transform.position
  @left = 0
end

def update
  @left -= Time.deltaTime if @left > 0
  shake = @left > 0 ? $power : 0
  transform.position = @home + Vector3.new(rand * shake, rand * shake, 0)
end

def on_trigger_enter(other)
  return unless other.CompareTag("Player")
  @left = 0.6
  Events.Emit("привет", "Ruby, #{$words.sample}!")
end
