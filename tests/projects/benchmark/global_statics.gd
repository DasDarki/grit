class_name GritGlobalStatics
extends RefCounted
## Static functions reached only from function bodies (call_checks.gd). Once the export strips those bodies, no
## declaration of the project depends on this class: the game loads and compiles it while it attaches the native
## code of the first function that calls it, and its own functions must still run natively.


static func triple(value: int) -> int:
	return _sum(value, value * 2)


static func _sum(left: int, right: int) -> int:
	return left + right
