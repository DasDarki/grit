class_name GritGlobalStatics
extends RefCounted
## Only function bodies in call_checks.gd reference this class. Once the export strips
## those bodies, no declaration depends on it. Grit must still compile the class and
## run its static functions natively.


static func triple(value: int) -> int:
	return _sum(value, value * 2)


static func _sum(left: int, right: int) -> int:
	return left + right
