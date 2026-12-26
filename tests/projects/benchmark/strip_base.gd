extends RefCounted
## Attaching child_type() must preserve methods already compiled on this base.


func earlier() -> int:
	return 42


func child_type() -> Script:
	return GritStripChild
