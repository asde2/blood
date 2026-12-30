СКРИПТЫ

Скрипт - это файл .js в этой папке. Язык: JavaScript, команды движка как в Unity.
Можно писать и на других языках: .ts .py .lua .gd .cs .java .cpp .blood .rs
Язык новых скриптов выбирается в окне «Скрипты». Примеры: файлы Lang*.
В редакторе: выбери объект, справа «Новый скрипт» или стрелками выбери готовый.
Поправил файл, сохранил, нажал F5 - работает. Собирать ничего не нужно.
Ошибка в скрипте игру не роняет: внизу появится файл, номер строки и причина.

КОГДА ВЫЗЫВАЕТСЯ
  function Start() { }                 один раз в начале
  function Update() { }                каждый кадр
  function OnTriggerEnter(other) { }   чего-то коснулся; ещё OnTriggerStay, OnTriggerExit
  function OnMouseDown() { }           по объекту щёлкнули

ПЕРЕМЕННЫЕ
  export let speed = 5        видно и меняется в редакторе
  let hp = 3                  обычная
  const max = 10              нельзя заменить

ЛУЧИ
  const hit = Physics.Raycast(transform.position, transform.forward, 50, "Enemy")
  if (hit) console.log(hit.gameObject.name, hit.distance)

ПЛИТКИ
  map.GetTile(x, y)   map.SetTile(x, y, 3)   map.WorldToCell(place)

МИР ИЗ БЛОКОВ
  Blocks.Get(place)   Blocks.Set(place, "stone")   Blocks.Break(place)   Blocks.Fill(a, b, "air")
  const hit = Blocks.Ray(from, direction, 6)       hit.block, hit.position, hit.place
  Игрок с киркой: MinerPlayer.js. Враги ночью: NightMobs.js и NightMob.js. Справка: «Мир из блоков».

ЭФФЕКТЫ
  Effects.Play("Взрыв", transform.position)     PlayEffect("Огонь")   на самом объекте

ХИТБОКСЫ
  hit.hitbox == "Голова"     SetHitbox("Меч", true)     function OnHitboxEnter(hit) { }

СОЗДАТЬ И УБРАТЬ
  GameObject.Create("Cube", new Vector3(0, 5, 0), { color: Color.red, body: "Dynamic", script: "Box", fields: { hp: 3 } })
  Instantiate("Пуля", position, { speed: 20 })     Destroy(b, 5)     function OnSpawn() { }     function OnDestroy() { }
  Pool.Warm("Пуля", 50)     Pool.Get("Пуля", position)     Pool.Return(gameObject)     запас вместо создания заново

СОХРАНЕНИЯ
  Save.Game("1", "подпись")     Save.Load("1")     Save.Has("1")     Save.List()     Save.Auto(60)
  Save.Set("квесты", list)     Save.Get("квесты", [])     переживает смену сцены     Готовое меню: SaveMenu.js

ДРУГИЕ СКРИПТЫ
  Player3D.health     имя скрипта это объект, на котором он висит     other.GetComponent("Enemy")
  export let target = null;     поле, куда объект можно перетащить мышью. [null] это список объектов

КАМЕРА
  CameraEyes.js от первого лица, CameraBehind.js за спиной: повесь на камеру, игрока перетащи в target

УМНЫЕ ВРАГИ, ДВИЖЕНИЯ, СИГНАЛЫ
  MoveTo(player, 3, 1.2)     сам обходит стены, вызывать каждый кадр. Готовый враг: Chaser.js
  Tween.Move(gameObject, new Vector3(0, 5, 0), 1)     плавно; ещё Rotate, Scale, Color, Value
  Events.Emit("открыть")     Events.On("открыть", x => { })     один скрипт говорит, другие слышат
  Input.GetKeyDown("pad a")     Input.Vibrate(0.7, 0.3)     геймпад

МЕНЮ И НАСТРОЙКИ
  UI.Button(x, y, 200, 40, "Играть")     Time.timeScale = 0     Cursor.visible = true
  Settings.sensitivity = 1.5     Settings.quality = "high"     Settings.fps = 144
  Settings.SetResolution(1920, 1080, true)     Готовое меню: PauseMenu.js

МЕЛОЧИ
  UI.Bar(20, 20, 240, 26, life / 100, Color.green, "Жизни")     UI.Image("coin.png", 20, 54, 32)
  UI.Message("Сохранено")     Screen.Flash(Color.red, 0.3)     Game.LoadScene("Уровень 2", 1)   плавно
  Sound.Music("music", 0.6)     Sound.Play("coin", 0.8, 1.5)   громкость и высота
  PlayerPrefs.SetObject("сумка", bag)     Random.Pick(list)     Mathf.PerlinNoise(x, y)

ЛАНДШАФТ И МАТЕРИАЛЫ
  land.transform.GetHeight(point)     Dig(point, 2, 1)   копает, с минусом насыпает     PaintGround(point, 2, 3)
  SetMaterial("Золото")     материал из окна «Материалы»

ПО СЕТИ И ВДВОЁМ
  Справа у объекта: «По сети», у камеры «Экран». Готовое меню: NetworkMenu.js, счёт: NetworkScore.js
  Network.Host()     Network.Join("192.168.0.5")     Network.Leave()     Network.isConnected     isOwner
  Всё вручную: Network.Manual()     Network.Send("имя", значение, кому)     Network.SendFast     Network.On("имя", (value, from) => { })     Пример: NetworkByHand.js
  Что разрешено игрокам: function AllowJoin(id, data) { }     AllowMessage     AllowMove
  Свой сервер: Проект, Сборка игры, Сервер. Network.isDedicated     function OnCommand(name, words) { }     Пример: ServerRules.js
  Rpc("Flash")   у всех     RpcServer, RpcOwner, RpcOthers, RpcTo(2, "Hello")     other.Damage(20)   сработает у его хозяина
  Network.Set("score", 5)     Network.Get("score", 0)     Input.device = "arrows"   клавиши этого игрока

ПОДРОБНО, С ПРИМЕРАМИ
  Меню «Справка» в редакторе или файлы docs\*.html рядом с ним.

ЭКРАНЫ, ДИАЛОГИ, КАТСЦЕНЫ, ПЕРЕВОДЫ
  Menu.Open("Пауза")                   открыть экран из окна «Интерфейс»
  function OnMenuClick(name) { }       на экране нажали кнопку
  Dialog.Start("Торговец")             начать диалог; готовый скрипт: Talker.js
  Cutscene.Play("Ворота")              включить катсцену; готовый скрипт: CutsceneZone.js
  Lang.Get("play")                     слово на языке игрока

ФИЗИКА, МАШИНЫ, ВЗРЫВЫ
  Physics.Explode(transform.position, 6, 14)     волна     gameObject.Ragdoll()     упасть куклой, Ragdoll(false) встать
  gameObject.Drive(газ, руль)     машина, готовый скрипт: CarDrive.js. В 2D едет и на A, D
  Готовое: Barrel.js, Mine.js, ThrowGrenade.js, Breakable.js, GrabThings.js, Grapple.js, Magnet.js, FloatBoat.js

ВОКСЕЛИ, ВЕТЕР И ПОГОДА
  gameObject.Dig(точка, 0.4)     выбить кубики     gameObject.Crumble(2)     рассыпать на куски
  World.windSpeed = 8     ветер     World.physics = "life"     вид физики: "game", "life", "cartoon"
  Готовое: VoxelGun.js, WeatherKeys.js

ДЛЯ ИГРЫ
  BagWindow.js инвентарь, QuestGiver.js задания, MiniMap.js карта, Health.js здоровье, Checkpoint.js точка сохранения,
  WaveSpawner.js волны врагов, Turret.js пушка, RaceTimer.js гонка, DayNight.js день и ночь, WeatherChange.js погода
  Что делает каждый, написано в его первой строке.
