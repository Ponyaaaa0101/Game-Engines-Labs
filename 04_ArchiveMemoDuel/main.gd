extends Control

const Rules = preload("res://rules.gd")
const DUEL := true
const LIMIT := 210
const TITLE := "Архив символов: дуэль"
const SYMBOLS := ["☀", "☾", "✦", "◈", "▲", "●", "✚", "■", "⬡", "◆"]
const COLORS := [Color("#ffce78"), Color("#b2ccff"), Color("#7beed1"), Color("#edafff"), Color("#8ee18f"), Color("#f9a2a3"), Color("#ffd199"), Color("#abd8f8"), Color("#b2ecbd"), Color("#efbdd7")]
const INK := Color("#ebf5f2")
const MUTED := Color("#9fb8bb")
const TEAM := [Color("#40d8a4"), Color("#ffa965")]
var game: Rules
var remaining: float
var waiting := 0.0
var transition := false
var playing := false
var grid: GridContainer
var banner: Label
var stats: Label
var action: Button
var cursors := [0, 0]
var cards: Array[Button] = []
var cursor_labels: Array[Label] = []

func _ready() -> void:
	var margin := MarginContainer.new()
	margin.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	for side in ["top", "bottom", "left", "right"]:
		margin.add_theme_constant_override("margin_" + side, 26)
	add_child(margin)
	var stack := VBoxContainer.new()
	stack.add_theme_constant_override("separation", 13)
	margin.add_child(stack)
	var top := HBoxContainer.new()
	stack.add_child(top)
	var title := make_label(TITLE, 34, INK)
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	top.add_child(title)
	action = Button.new()
	action.add_theme_font_size_override("font_size", 17)
	action.text = "Начать"
	action.custom_minimum_size = Vector2(132, 42)
	action.pressed.connect(start)
	style_button(action, Color("#214c49"))
	top.add_child(action)
	stats = make_label("", 19, Color("#87e6cc"))
	stack.add_child(stats)
	banner = make_label("Откройте весь архив парных символов", 22, INK)
	banner.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	stack.add_child(banner)
	var center := CenterContainer.new()
	center.size_flags_vertical = Control.SIZE_EXPAND_FILL
	stack.add_child(center)
	grid = GridContainer.new()
	grid.add_theme_constant_override("h_separation", 10)
	grid.add_theme_constant_override("v_separation", 10)
	center.add_child(grid)
	var help := make_label("И1: WASD + F     И2: стрелки + Enter     R — заново", 16, MUTED)
	help.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	stack.add_child(help)
	stats.text = "3 поля  /  %d:%02d" % [floori(LIMIT / 60.0), LIMIT % 60]
	remaining = LIMIT
	load_board()
	action.grab_focus()

func make_label(value: String, size: int, color: Color) -> Label:
	var label := Label.new()
	label.text = value
	label.add_theme_font_size_override("font_size", size)
	label.add_theme_color_override("font_color", color)
	return label

func box(fill: Color, outline: Color, width: int = 1) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = fill
	style.border_color = outline
	style.set_border_width_all(width)
	style.set_corner_radius_all(10)
	return style

func style_button(button: Button, fill: Color) -> void:
	button.add_theme_stylebox_override("normal", box(fill, fill.lightened(0.21)))
	button.add_theme_stylebox_override("hover", box(fill.lightened(0.14), Color("#e0fff3"), 2))
	button.add_theme_stylebox_override("pressed", box(fill.lightened(0.22), Color("#e0fff3"), 2))
	button.add_theme_stylebox_override("disabled", box(fill.darkened(0.08), fill.lightened(0.20)))
	button.add_theme_stylebox_override("focus", box(Color.TRANSPARENT, Color("#ffffff"), 3))

func start() -> void:
	game = Rules.new(DUEL)
	remaining = LIMIT
	waiting = 0.0
	transition = false
	playing = true
	action.text = "Заново"
	banner.text = "Откройте две карты"
	load_board()
	update_stats()
	action.release_focus()

func load_board() -> void:
	for card in cards:
		grid.remove_child(card)
		card.queue_free()
	cards.clear()
	cursor_labels.clear()
	var size: Vector2i = Rules.SIZES[game.stage if game else 0]
	grid.columns = size.x
	cursors = [0, size.x * size.y - 1]
	for index in range(size.x * size.y):
		var card := Button.new()
		card.custom_minimum_size = Vector2(126, 91)
		card.add_theme_font_size_override("font_size", 37)
		card.mouse_filter = Control.MOUSE_FILTER_IGNORE
		card.focus_mode = Control.FOCUS_NONE
		var pointer := make_label("", 15, INK)
		pointer.position = Vector2(9, 4)
		pointer.mouse_filter = Control.MOUSE_FILTER_IGNORE
		card.add_child(pointer)
		cursor_labels.append(pointer)
		grid.add_child(card)
		cards.append(card)
	refresh_cards()

func refresh_cards() -> void:
	for index in cards.size():
		var card := cards[index]
		var color := MUTED
		var fill := Color("#133444")
		var matched := game != null and game.solved.has(index)
		card.text = "◇"
		if game and (matched or index in game.opened):
			var symbol := game.deck[index]
			color = COLORS[symbol]
			card.text = SYMBOLS[symbol]
			fill = TEAM[game.solved[index]].darkened(0.65) if matched else Color("#38526c")
		style_button(card, fill)
		for state in ["font_color", "font_hover_color", "font_pressed_color", "font_focus_color", "font_disabled_color"]:
			card.add_theme_color_override(state, color)
		card.disabled = matched or not playing
		var ids: Array[String] = []
		for player in 2:
			if playing and cursors[player] == index:
				ids.append(("▶" if game.active == player else "") + "И%d" % (player + 1))
		cursor_labels[index].text = "  ".join(ids)

func pick(index: int) -> void:
	if not playing or waiting > 0.0:
		return
	match game.choose(index):
		Rules.Result.IGNORED:
			return
		Rules.Result.FIRST:
			banner.text = "Найдите такую же карту"
		Rules.Result.MISS:
			banner.text = "Разные символы"
			waiting = 0.85
		Rules.Result.MATCH:
			banner.text = "Пара найдена"
			if game.solved.size() == game.deck.size():
				if game.stage == Rules.SIZES.size() - 1:
					finish(true)
				else:
					banner.text = "Поле открыто. Готовим следующее…"
					waiting = 1.0
					transition = true
	refresh_cards()
	update_stats()

func _process(delta: float) -> void:
	if not playing:
		return
	if waiting > 0.0:
		waiting -= delta
		if waiting <= 0.0:
			if transition:
				transition = false
				game.stage += 1
				game.load_stage()
				load_board()
				action.release_focus()
			else:
				game.close_miss()
				refresh_cards()
			banner.text = "Откройте две карты"
	remaining = maxf(0.0, remaining - delta)
	update_stats()
	if remaining == 0.0:
		finish(false)

func update_stats() -> void:
	var seconds := ceili(remaining)
	var clock := "%02d:%02d" % [floori(seconds / 60.0), seconds % 60]
	var side := "Пары %d / 24" % game.score[0]
	if DUEL:
		side = "И1  %d    И2  %d    Ход И%d" % [game.score[0], game.score[1], game.active + 1]
		stats.add_theme_color_override("font_color", TEAM[game.active])
	stats.text = "Поле %d / 3    %s    %s    Попытки %d" % [game.stage + 1, clock, side, game.moves]

func finish(won: bool) -> void:
	playing = false
	action.text = "Ещё раз"
	var reason := "Архив открыт" if won else "Время вышло"
	if DUEL:
		if game.score[0] == game.score[1]:
			banner.text = reason + " — ничья"
		else:
			var winner := 1 if game.score[0] > game.score[1] else 2
			banner.text = reason + " — победил игрок %d" % winner
	else:
		banner.text = "%s — найдено %d из 24 пар" % [reason, game.score[0]]
	refresh_cards()
	action.grab_focus()

func _unhandled_key_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and event.physical_keycode == KEY_R:
		start()
func _input(event: InputEvent) -> void:
	if not playing or not event is InputEventKey or not event.pressed or event.echo:
		return
	var player := 0
	var direction := Vector2i.ZERO
	var confirm := false
	match event.physical_keycode:
		KEY_W: direction.y = -1
		KEY_S: direction.y = 1
		KEY_A: direction.x = -1
		KEY_D: direction.x = 1
		KEY_F: confirm = true
		KEY_UP:
			player = 1
			direction.y = -1
		KEY_DOWN:
			player = 1
			direction.y = 1
		KEY_LEFT:
			player = 1
			direction.x = -1
		KEY_RIGHT:
			player = 1
			direction.x = 1
		KEY_ENTER, KEY_KP_ENTER:
			player = 1
			confirm = true
		_:
			return
	get_viewport().set_input_as_handled()
	if confirm:
		if player == game.active:
			pick(cursors[player])
		return
	var size: Vector2i = Rules.SIZES[game.stage]
	var cell := Vector2i(cursors[player] % size.x, floori(float(cursors[player]) / size.x)) + direction
	cell = cell.clamp(Vector2i.ZERO, size - Vector2i.ONE)
	cursors[player] = cell.y * size.x + cell.x
	refresh_cards()
