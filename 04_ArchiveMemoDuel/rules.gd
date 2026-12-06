extends RefCounted

enum Result { FIRST, MATCH, MISS, IGNORED }
const SIZES := [Vector2i(4, 3), Vector2i(4, 4), Vector2i(5, 4)]
var deck: Array[int] = []
var opened: Array[int] = []
var solved: Dictionary = {}
var score := [0, 0]
var active := 0
var moves := 0
var stage := 0
var duel: bool

func _init(two_players: bool) -> void:
	duel = two_players
	load_stage()

func load_stage() -> void:
	opened.clear()
	solved.clear()
	deck.clear()
	var size: Vector2i = SIZES[stage]
	for symbol in range(floori(size.x * size.y / 2.0)):
		deck.append(symbol)
		deck.append(symbol)
	deck.shuffle()

func choose(index: int) -> Result:
	if index < 0 or index >= deck.size() or index in opened or solved.has(index) or opened.size() == 2:
		return Result.IGNORED
	opened.append(index)
	if opened.size() == 1:
		return Result.FIRST
	moves += 1
	var first := opened[0]
	if deck[first] != deck[index]:
		return Result.MISS
	solved[first] = active
	solved[index] = active
	score[active] += 1
	opened.clear()
	return Result.MATCH

func close_miss() -> void:
	opened.clear()
	if duel:
		active = 1 - active